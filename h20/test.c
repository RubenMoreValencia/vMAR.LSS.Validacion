#include "lss_h20_validacion.h"
#include "vmar_lss_expansion/curacion.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"H20 FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(int argc,char **argv){
 CHECK(argc==2);
 lss_es_bundle *es=NULL;lss_es_error err;lss_h20_session *q=NULL;
 lss_h20_result *a=NULL,*b=NULL,*c=NULL;
 CHECK(!lss_es_load(argv[1],&es,&err));CHECK(!lss_h20_session_create(&q));
 const char *sa="La evidencia confirma la mejora.",*sb="Evidence does not confirm improvement.";
 CHECK(!lss_h20_analyze(es,"docA","es",sa,"Que evidencia",&a));
 CHECK(!lss_h20_analyze(es,"docB","en",sb,"What evidence?",&b));
 CHECK(lss_h20_get_metrics(a).observatorio_available&& !lss_h20_get_metrics(b).observatorio_available);
 size_t pa=(size_t)(strstr(sa,"confirma")-sa),pb=(size_t)(strstr(sb,"confirm")-sb);
 int stored=0;CHECK(!lss_h20_commit(q,a,1,0,pa,pa+8,&stored)&&stored);
 CHECK(!lss_h20_commit(q,b,1,0,pb,pb+7,&stored)&&stored);
 size_t n=0;CHECK(!lss_memory_disagreements(lss_h20_memory(q),NULL,0,&n)&&n==1);
 CHECK(lss_h20_commit(q,b,1,0,pb,pb+7,&stored)==LSS_H20_REVISION);
 CHECK(lss_h20_commit(q,b,2,0,0,strlen(sb)+1,&stored)==LSS_H20_SPAN);
 CHECK(!lss_h20_analyze(es,"docB","en","Evidence confirms improvement.","What evidence?",&c));
 CHECK(!lss_h20_commit(q,c,2,SIZE_MAX,0,0,&stored)&&!stored);
 CHECK(!lss_memory_disagreements(lss_h20_memory(q),NULL,0,&n)&&n==0);
 FILE *json=tmpfile();CHECK(json&&lss_obs_write_json(lss_h20_observatorio(a),json)==0);fclose(json);
 lss_mlng_signature sig;CHECK(!lss_h20_signature_at(a,0,&sig));
 double features[]={.9,.8,.9,.9};lss_rel_result score;
 CHECK(!lss_mlng_assess(&sig,"r","docA",features,1,0,&score)&&score.decision==LSS_REL_RELEVANT);
 lss_cur_item item={"r","docA",sig.producer,"acquisition",1,sig.evidence.start,sig.evidence.end,
  1,1,0,score.score,{.9,.8,.9,.9},2};
 lss_cur_queue *cur=NULL;size_t selected=0;uint64_t spent=0;
 CHECK(!lss_cur_create(&item,1,&cur));
 CHECK(!lss_cur_select(cur,LSS_CUR_ACTIVE,2,1,&selected,&spent)&&selected==1&&spent==2);
 CHECK(!lss_cur_review(cur,"r",1,LSS_CUR_ACCEPTED,1,2,"revisor","evidencia"));
 lss_cur_free(cur);lss_h20_free(a);lss_h20_free(b);lss_h20_free(c);
 lss_h20_session_free(q);lss_es_free(es);puts("H20 interoperabilidad PASS");return 0;
}
