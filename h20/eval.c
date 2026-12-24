#include "lss_h20_validacion.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>
#include <inttypes.h>
#include <time.h>
enum {MAX=512,LINE=8192};
typedef struct {char id[96],doc[201];uint32_t rev;} identity;
static identity ids[MAX];
static int ident(const char *s,size_t max){
 if(!s||!*s||strlen(s)>=max)return 0;
 for(;*s;s++)if(!((*s>='a'&&*s<='z')||(*s>='A'&&*s<='Z')||
  (*s>='0'&&*s<='9')||*s=='_'||*s=='-'))return 0;
 return 1;
}
static int num(const char *s,uint64_t *v){
 if(!s||!*s||*s=='-'||*s=='+')return 0;
 char *end;errno=0;unsigned long long n=strtoull(s,&end,10);
 if(errno||*end)return 0;*v=(uint64_t)n;return 1;
}
static int fields(char *s,char **v,size_t n){
 size_t len=strlen(s);if(!len||s[len-1]!='\n')return 0;s[--len]=0;
 if(len&&s[len-1]=='\r')s[--len]=0;
 for(size_t i=0;i<n;i++){v[i]=s;char *p=strchr(s,'\t');
  if(i<n-1){if(!p)return 0;*p=0;s=p+1;}else if(p)return 0;}
 return 1;
}
static uint64_t fingerprint(const char *s){
 uint64_t h=UINT64_C(14695981039346656037);
 for(;*s;s++){h^=(unsigned char)*s;h*=UINT64_C(1099511628211);}return h;
}
static const char *safe(const char *s){return s&&*s?s:"-";}
static const char *case_for(const lss_mem_view *v,size_t n){
 for(size_t i=0;i<n;i++)if(ids[i].rev==v->revision&&!strcmp(ids[i].doc,v->document_id))return ids[i].id;
 return NULL;
}
int main(int argc,char **argv){
 if(argc!=5){fprintf(stderr,"uso: lss_h20_eval recursos_es corpus.tsv directorio_obs directorio_integrado\n");return 2;}
 lss_es_bundle *es=NULL;lss_es_error err;lss_h20_session *session=NULL;
 FILE *f=NULL;int rc=3;size_t n=0;
 if(lss_es_load(argv[1],&es,&err)||lss_h20_session_create(&session))goto done;
 f=fopen(argv[2],"r");if(!f)goto done;
 char line[LINE];
 if(!fgets(line,sizeof line,f)||strcmp(line,"case\tdoc\tlang\trevision\tsource\tquestion\tanchor\tpred_start\tpred_end\n"))goto done;
 while(fgets(line,sizeof line,f)){
  char *v[9];uint64_t rev,ps,pe;
  if(n>=MAX||!fields(line,v,9)||!ident(v[0],96)||!ident(v[1],201)||
     !num(v[3],&rev)||!rev||rev>UINT32_MAX||!num(v[7],&ps)||!num(v[8],&pe)||
     ps>SIZE_MAX||pe>SIZE_MAX)goto done;
  for(size_t j=0;j<n;j++)if(!strcmp(ids[j].id,v[0]))goto done;
  size_t anchor=SIZE_MAX;uint64_t idx;
  if(strcmp(v[6],"-")){
   if(!num(v[6],&idx)||idx>SIZE_MAX)goto done;anchor=(size_t)idx;
  }
  strcpy(ids[n].id,v[0]);strcpy(ids[n].doc,v[1]);ids[n].rev=(uint32_t)rev;
  clock_t start=clock();lss_h20_result *r=NULL;int stored=0;
  if(lss_h20_analyze(es,v[1],v[2],v[4],v[5],&r)!=LSS_H20_OK)goto done;
  /* Anchor 0 requests the first candidate if one exists. Missing extraction
     is recorded as an unanchored revision, never as a fabricated relation. */
  if(anchor==0&&lss_h20_signature_count(r)==0)anchor=SIZE_MAX;
  if(lss_h20_commit(session,r,(uint32_t)rev,anchor,(size_t)ps,(size_t)pe,&stored)){
   lss_h20_free(r);goto done;
  }
  clock_t end=clock();
  {
   char path[4096];int k=snprintf(path,sizeof path,"%s/%s.json",argv[4],v[0]);
   if(k<0||(size_t)k>=sizeof path){lss_h20_free(r);goto done;}
   FILE *json=fopen(path,"w");if(!json){lss_h20_free(r);goto done;}
   int bad=lss_h20_write_json(r,(uint32_t)rev,json)!=LSS_H20_OK;
   if(fclose(json))bad=1;
   if(bad){lss_h20_free(r);goto done;}
  }
  const lss_obs_result *obs=lss_h20_observatorio(r);
  if(obs){
   char path[4096];int k=snprintf(path,sizeof path,"%s/%s.json",argv[3],v[0]);
   if(k<0||(size_t)k>=sizeof path){lss_h20_free(r);goto done;}
   FILE *json=fopen(path,"w");if(!json){lss_h20_free(r);goto done;}
   int bad=lss_obs_write_json(obs,json)!=LSS_OBS_OK;
   if(fclose(json))bad=1;
   if(bad){lss_h20_free(r);goto done;}
  }
  double ms=start==(clock_t)-1||end==(clock_t)-1?-1:
   1000.0*(double)(end-start)/CLOCKS_PER_SEC;
  lss_h20_metrics m=lss_h20_get_metrics(r);
  printf("D\t%s\t%s\t%s\t%" PRIu64 "\t%s\t%zu\t%016" PRIx64 "\t%.6f\t%zu\t%zu\t%zu\t%zu\t%zu\t%d\t%zu\t%zu\t%zu\t%d\n",
   v[0],v[1],v[2],rev,m.profile,strlen(v[4]),fingerprint(v[4]),ms,m.tokens,m.dependencies,
   m.relations,m.mapped,m.unresolved,m.observatorio_available,m.obs_evidence,m.obs_selected,
   m.obs_transformations,stored);
  for(size_t i=0;i<lss_h20_signature_count(r);i++){
   lss_mlng_signature s;
   if(lss_h20_signature_at(r,i,&s)){lss_h20_free(r);goto done;}
   printf("S\t%s\t%zu\t%s\t%s\t%s\t%s\t%s\t%s\t%zu\t%zu\t%d\n",
    v[0],i,safe(s.subject),safe(s.relation),safe(s.object),safe(s.polarity),safe(s.modality),
    safe(s.producer),s.evidence.start,s.evidence.end,s.resolved);
  }
  lss_h20_free(r);n++;
 }
 if(ferror(f)||!n)goto done;
 const lss_memory *mem=lss_h20_memory(session);size_t needed=0;
 if(lss_memory_disagreements(mem,NULL,0,&needed))goto done;
 lss_mem_disagreement *pairs=needed?calloc(needed,sizeof *pairs):NULL;
 if(needed&&!pairs)goto done;
 if(lss_memory_disagreements(mem,pairs,needed,&needed)){free(pairs);goto done;}
 for(size_t i=0;i<needed;i++){
  lss_mem_view a,b;
  if(lss_memory_at(mem,pairs[i].left,&a)||lss_memory_at(mem,pairs[i].right,&b)){free(pairs);goto done;}
  const char *x=case_for(&a,n),*y=case_for(&b,n);
  if(!x||!y){free(pairs);goto done;}printf("P\t%s\t%s\n",x,y);
 }
 free(pairs);
 printf("M\t%zu\t%zu\t%zu\n",lss_memory_document_count(mem),lss_memory_observation_count(mem),needed);
 rc=ferror(stdout)?3:0;
done:
 if(rc)fprintf(stderr,"H20: corpus, revision o motor invalido\n");
 if(f)fclose(f);lss_h20_session_free(session);lss_es_free(es);return rc;
}
