#include "lss_h18_metrics.h"
#include <string.h>
#include <stdint.h>
typedef struct {const lss_cur_event *last;} cursor;
int lss_h18_audit(const lss_cur_event *e,size_t n,lss_h18_metrics *out){
 if(!out||(!e&&n)||n>LSS_CUR_MAX_EVENTS)return 0;
 cursor seen[LSS_CUR_MAX_ITEMS]={0};size_t ns=0;lss_h18_metrics m={0};
 for(size_t i=0;i<n;i++){
  const lss_cur_event *v=&e[i];
  if(v->sequence!=i+1||!memchr(v->id,0,sizeof v->id)||!*v->id||
   !memchr(v->document,0,sizeof v->document)||!memchr(v->model,0,sizeof v->model)||
   !memchr(v->actor,0,sizeof v->actor)||!memchr(v->reason,0,sizeof v->reason))return 0;
  size_t j=0;while(j<ns&&strcmp(seen[j].last->id,v->id))j++;
  const lss_cur_event *p=j<ns?seen[j].last:NULL;
  if(!p){
   if(ns==LSS_CUR_MAX_ITEMS||v->revision!=1||v->kind!=LSS_CUR_SELECT)return 0;
  }else if(v->revision!=p->revision+1||strcmp(v->document,p->document)||
    strcmp(v->model,p->model)||v->source_revision!=p->source_revision||
    v->start!=p->start||v->end!=p->end||v->estimated_cost!=p->estimated_cost)return 0;
  if(!v->estimated_cost||!v->source_revision||v->end<=v->start||!*v->actor||!*v->reason)return 0;
  if(v->kind==LSS_CUR_SELECT){
   if((p&&p->state!=LSS_CUR_PENDING)||v->state!=LSS_CUR_RESERVED||v->label!=-1||v->actual_cost)return 0;
   if(UINT64_MAX-m.estimated<v->estimated_cost)return 0;
   m.selections++;m.estimated+=v->estimated_cost;
  }else if(v->kind==LSS_CUR_REVIEW){
   if(!p||p->state!=LSS_CUR_RESERVED||
      (v->state!=LSS_CUR_ACCEPTED&&v->state!=LSS_CUR_REJECTED&&v->state!=LSS_CUR_DEFERRED))return 0;
   if(v->state==LSS_CUR_ACCEPTED){
    if(v->label!=0&&v->label!=1)return 0;
    m.accepted++;if(v->label)m.positive++;else m.negative++;
   }else{
    if(v->label!=-1)return 0;
    if(v->state==LSS_CUR_REJECTED)m.rejected++;else m.deferred++;
   }
   if(UINT64_MAX-m.actual<v->actual_cost)return 0;
   m.actual+=v->actual_cost;
  }else if(v->kind==LSS_CUR_REOPEN){
   if(!p||p->state==LSS_CUR_PENDING||v->state!=LSS_CUR_PENDING||v->label!=-1||v->actual_cost)return 0;
   m.reopened++;
  }else return 0;
  if(!p)ns++;seen[j].last=v;
 }
 *out=m;return 1;
}
