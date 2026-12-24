#include "lss_h20_validacion.h"
#include <stdlib.h>
#include <string.h>
struct lss_h20_session {lss_memory *memory;};
lss_h20_status lss_h20_session_create(lss_h20_session **out){
 if(!out)return LSS_H20_ARGUMENT;*out=NULL;
 lss_h20_session *s=calloc(1,sizeof *s);if(!s)return LSS_H20_MEMORY;
 if(lss_memory_create(&s->memory)){free(s);return LSS_H20_MEMORY;}
 *out=s;return LSS_H20_OK;
}
void lss_h20_session_free(lss_h20_session *s){if(s){lss_memory_free(s->memory);free(s);}}
const lss_memory *lss_h20_memory(const lss_h20_session *s){return s?s->memory:NULL;}
lss_h20_status lss_h20_commit(lss_h20_session *session,const lss_h20_result *r,uint32_t rev,
 size_t index,size_t ps,size_t pe,int *stored){
 if(!session||!r||!rev||!stored)return LSS_H20_ARGUMENT;
 *stored=0;const vmar_lss_document *doc=lss_h20_document(r);
 const char *id=vmar_lss_document_id(doc),*text=vmar_lss_document_text(doc);
 lss_mem_observation o={0};size_t n=0;
 if(index!=SIZE_MAX){
  lss_mlng_signature s;
  if(lss_h20_signature_at(r,index,&s)!=LSS_H20_OK)return LSS_H20_ARGUMENT;
  if(s.resolved){
   if(ps>=pe||ps<s.evidence.start||pe>s.evidence.end||
      vmar_lss_span_validate(doc,(vmar_lss_span){ps,pe})!=VMAR_LSS_OK)return LSS_H20_SPAN;
   if(strcmp(s.polarity,"positive")&&strcmp(s.polarity,"negative"))return LSS_H20_ARGUMENT;
   if(strcmp(s.modality,"asserted")&&strcmp(s.modality,"possible"))return LSS_H20_ARGUMENT;
   int possible=!strcmp(s.modality,"possible");
   o=(lss_mem_observation){s.subject,s.relation,s.object,s.producer,s.evidence.start,s.evidence.end,ps,pe,
    !strcmp(s.polarity,"negative")?LSS_MEM_NEGATIVE:LSS_MEM_POSITIVE,
    possible?LSS_MEM_POSSIBLE:LSS_MEM_UNMARKED,
    possible?LSS_MEM_QUALIFIED:LSS_MEM_ASSERTED_TEXT};
   n=1;
  }
 }
 lss_mem_status st=lss_memory_commit(session->memory,id,rev,text,n?&o:NULL,n);
 if(st==LSS_MEM_REVISION)return LSS_H20_REVISION;
 if(st==LSS_MEM_MEMORY)return LSS_H20_MEMORY;
 if(st!=LSS_MEM_OK)return LSS_H20_ARGUMENT;
 *stored=(int)n;return LSS_H20_OK;
}
