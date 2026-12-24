#include "lss_h18_metrics.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"H18 FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 lss_cur_item a[]={
  {"a","docA","m1","acquisition",1,0,5,1,1,0,.5,{.2,.2,.2,.2},2},
  {"b","docB","m1","acquisition",1,0,5,1,1,0,.5,{.8,.8,.8,.8},2},
  {"c","docC","m1","acquisition",1,0,5,1,1,0,.9,{.2,.2,.2,.2},1}};
 lss_cur_queue *q=NULL;size_t n,need;uint64_t cost;
 a[0].partition="test";CHECK(lss_cur_create(a,3,&q)==LSS_CUR_DATA&&!q);
 a[0].partition="acquisition";CHECK(lss_cur_create(a,3,&q)==LSS_CUR_OK);
 CHECK(lss_cur_select(q,LSS_CUR_ACTIVE,4,2,&n,&cost)==LSS_CUR_OK&&n==2&&cost==4);
 const lss_cur_event *e=lss_cur_event_at(q,0);CHECK(e&&!strcmp(e->id,"a")&&e->revision==1);
 CHECK(lss_cur_review(q,"a",0,LSS_CUR_ACCEPTED,1,3,"Ana","evidencia") == LSS_CUR_STALE);
 CHECK(lss_cur_review(q,"a",1,LSS_CUR_ACCEPTED,1,3,"Ana","evidencia")==LSS_CUR_OK);
 CHECK(lss_cur_review(q,"a",2,LSS_CUR_ACCEPTED,0,3,"Ana","duplicada")==LSS_CUR_STATE);
 CHECK(lss_cur_export(q,NULL,0,&need)==LSS_CUR_OK&&need==1);
 CHECK(lss_cur_reopen(q,"a",2,"Ana","correccion")==LSS_CUR_OK);
 CHECK(lss_cur_export(q,NULL,0,&need)==LSS_CUR_OK&&need==0);
 CHECK(lss_cur_review(q,"a",3,LSS_CUR_ACCEPTED,0,1,"Ana","sin reserva")==LSS_CUR_STATE);
 const lss_cur_event *first=lss_cur_event_at(q,1);
 CHECK(first&&first->kind==LSS_CUR_SELECT);
 CHECK(lss_cur_review(q,first->id,first->revision,LSS_CUR_DEFERRED,-1,2,"Luis","duda")==LSS_CUR_OK);
 lss_cur_event events[16];n=lss_cur_event_count(q);
 for(size_t i=0;i<n;i++)events[i]=*lss_cur_event_at(q,i);
 lss_h18_metrics m;CHECK(lss_h18_audit(events,n,&m)&&m.accepted==1&&m.deferred==1&&m.reopened==1);
 events[0].revision=4;CHECK(!lss_h18_audit(events,n,&m));
 lss_cur_free(q);q=NULL;
 CHECK(lss_cur_create(a,3,&q)==LSS_CUR_OK);
 CHECK(lss_cur_select(q,LSS_CUR_FIFO,4,2,&n,&cost)==LSS_CUR_OK&&n==2);
 CHECK(lss_cur_review(q,"a",1,LSS_CUR_ACCEPTED,0,3,"Ana","negativa")==LSS_CUR_OK);
 CHECK(lss_cur_review(q,"b",1,LSS_CUR_ACCEPTED,1,2,"Luis","positiva")==LSS_CUR_OK);
 lss_rel_labeled labels[2];CHECK(lss_cur_export(q,labels,1,&need)==LSS_CUR_CAPACITY&&need==2);
 CHECK(lss_cur_export(q,labels,2,&need)==LSS_CUR_OK&&need==2);
 CHECK(labels[0].label==0&&labels[1].label==1&&!strcmp(labels[0].item.id,"a"));
 lss_rel_model *model=NULL;CHECK(lss_rel_fit(labels,need,42,&model)==LSS_REL_OK);
 lss_rel_result result;CHECK(lss_rel_predict(model,LSS_REL_PROTO,&labels[0].item,&result)==LSS_REL_OK);
 lss_rel_free(model);lss_cur_free(q);puts("H18 curacion contratos PASS");return 0;
}
