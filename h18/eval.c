#include "lss_h18_metrics.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <inttypes.h>
#include <math.h>
enum {MAX=LSS_CUR_MAX_ITEMS,LINE=2048};
typedef struct {char line[LINE];lss_cur_item item;} poolrow;
typedef struct {char line[LINE];char *id,*actor,*reason;int action,label;uint64_t cost;} reviewrow;
static poolrow pool[MAX];static reviewrow reviews[MAX];
static int fields(char *s,char **v,int n){
 size_t k=strlen(s);if(!k||s[k-1]!='\n')return 0;s[--k]=0;if(k&&s[k-1]=='\r')s[--k]=0;
 for(int i=0;i<n;i++){v[i]=s;char *p=strchr(s,'\t');if(i<n-1){if(!p)return 0;*p=0;s=p+1;}else if(p)return 0;}
 return 1;
}
static int number(const char *s,uint64_t *out){
 if(!s||!*s||*s=='-'||*s=='+')return 0;
 char *end;errno=0;unsigned long long v=strtoull(s,&end,10);
 if(errno||*end)return 0;*out=(uint64_t)v;return 1;
}
static int realnum(const char *s,double *out){
 char *end;errno=0;double v=strtod(s,&end);
 if(errno||end==s||*end||!isfinite(v)||v<0||v>1)return 0;*out=v;return 1;
}
static size_t readpool(const char *path){
 FILE *f=fopen(path,"r");if(!f)return 0;
 char line[LINE];size_t n=0;
 if(!fgets(line,sizeof line,f)||strcmp(line,"id\tdoc\tpartition\tmodel\tsource_revision\tstart\tend\tevidence\tscope\tconflict\tscore\tcost\tf0\tf1\tf2\tf3\n"))goto fail;
 while(n<MAX&&fgets(pool[n].line,LINE,f)){
  char *v[16];uint64_t a[6],cost;double score;
  if(!fields(pool[n].line,v,16))goto fail;
  for(int j=0;j<6;j++)if(!number(v[4+j],&a[j]))goto fail;
  if(a[3]>1||a[4]>1||a[5]>1)goto fail;
  if(!number(v[11],&cost)||cost>UINT32_MAX||!realnum(v[10],&score))goto fail;
  lss_cur_item *x=&pool[n].item;
  *x=(lss_cur_item){v[0],v[1],v[3],v[2],a[0],(size_t)a[1],(size_t)a[2],
     (int)a[3],(int)a[4],(int)a[5],score,{0},(uint32_t)cost};
  for(int j=0;j<4;j++)if(!realnum(v[12+j],&x->f[j]))goto fail;
  n++;
 }
 if(ferror(f)||(n==MAX&&fgetc(f)!=EOF))goto fail;
 fclose(f);return n;
fail:fclose(f);return 0;
}
static size_t readreviews(const char *path){
 FILE *f=fopen(path,"r");if(!f)return 0;
 char line[LINE];size_t n=0;
 if(!fgets(line,sizeof line,f)||strcmp(line,"id\taction\tlabel\tcost\tactor\treason\n"))goto fail;
 while(n<MAX&&fgets(reviews[n].line,LINE,f)){
  char *v[6];uint64_t cost,label;
  if(!fields(reviews[n].line,v,6)||!number(v[3],&cost))goto fail;
  int action=!strcmp(v[1],"accept")?LSS_CUR_ACCEPTED:!strcmp(v[1],"reject")?LSS_CUR_REJECTED:
             !strcmp(v[1],"defer")?LSS_CUR_DEFERRED:-1;
  if(action<0)goto fail;
  int lab=-1;
  if(action==LSS_CUR_ACCEPTED){if(!number(v[2],&label)||label>1)goto fail;lab=(int)label;}
  else if(strcmp(v[2],"-1"))goto fail;
  for(size_t j=0;j<n;j++)if(!strcmp(reviews[j].id,v[0]))goto fail;
  reviews[n].id=v[0];reviews[n].actor=v[4];reviews[n].reason=v[5];
  reviews[n].action=action;reviews[n].label=lab;reviews[n].cost=cost;n++;
 }
 if(ferror(f)||(n==MAX&&fgetc(f)!=EOF))goto fail;
 fclose(f);return n;
fail:fclose(f);return 0;
}
int main(int argc,char **argv){
 uint64_t budget,limit;
 if(argc!=7||!number(argv[4],&budget)||!number(argv[5],&limit)||limit>MAX)return 2;
 lss_cur_policy policy;
 if(!strcmp(argv[3],"active"))policy=LSS_CUR_ACTIVE;
 else if(!strcmp(argv[3],"fifo"))policy=LSS_CUR_FIFO;else return 2;
 size_t n=readpool(argv[1]);if(!n){fprintf(stderr,"pool invalido\n");return 2;}
 lss_cur_item items[MAX];for(size_t i=0;i<n;i++)items[i]=pool[i].item;
 lss_cur_queue *q=NULL;
 if(lss_cur_create(items,n,&q)!=LSS_CUR_OK){fprintf(stderr,"contrato pool invalido\n");return 2;}
 size_t selected;uint64_t spent;
 if(lss_cur_select(q,policy,budget,(size_t)limit,&selected,&spent)!=LSS_CUR_OK)goto fail;
 /* Review data is opened only after selection. */
 size_t nr=readreviews(argv[2]);if(!nr){fprintf(stderr,"revision invalida\n");goto fail;}
 for(size_t i=0;i<selected;i++){
  const lss_cur_event *ev=lss_cur_event_at(q,i);size_t j=0;
  while(j<nr&&strcmp(reviews[j].id,ev->id))j++;
  if(j==nr||lss_cur_review(q,ev->id,ev->revision,(lss_cur_state)reviews[j].action,
      reviews[j].label,reviews[j].cost,reviews[j].actor,reviews[j].reason)!=LSS_CUR_OK)goto fail;
 }
 size_t ne=lss_cur_event_count(q);lss_cur_event events[LSS_CUR_MAX_EVENTS];
 for(size_t i=0;i<ne;i++)events[i]=*lss_cur_event_at(q,i);
 lss_h18_metrics m;if(!lss_h18_audit(events,ne,&m))goto fail;
 FILE *s=fopen(argv[6],"w");if(!s)goto fail;
 fprintf(s,"selections\taccepted\trejected\tdeferred\treopened\tpositive\tnegative\testimated\tactual\n");
 fprintf(s,"%zu\t%zu\t%zu\t%zu\t%zu\t%zu\t%zu\t%" PRIu64 "\t%" PRIu64 "\n",
  m.selections,m.accepted,m.rejected,m.deferred,m.reopened,m.positive,m.negative,m.estimated,m.actual);
 if(fclose(s))goto fail;
 puts("sequence\tid\tdoc\tmodel\tsource_revision\trevision\tkind\tstate\tlabel\testimate\tactual\tuncertainty\tdiversity\tpriority\tactor\treason\tstart\tend");
 for(size_t i=0;i<ne;i++){
  const lss_cur_event *e=&events[i];
  printf("%zu\t%s\t%s\t%s\t%" PRIu64 "\t%" PRIu64 "\t%d\t%d\t%d\t%" PRIu32 "\t%" PRIu64 "\t%.17g\t%.17g\t%.17g\t%s\t%s\t%zu\t%zu\n",
   e->sequence,e->id,e->document,e->model,e->source_revision,e->revision,e->kind,e->state,
   e->label,e->estimated_cost,e->actual_cost,e->uncertainty,e->diversity,e->priority,
   e->actor,e->reason,e->start,e->end);
 }
 lss_cur_free(q);return ferror(stdout)?3:0;
fail:lss_cur_free(q);return 3;
}
