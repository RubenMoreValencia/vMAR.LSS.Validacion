#ifndef LSS_H20_VALIDACION_H
#define LSS_H20_VALIDACION_H
#include "vmar_lss_observatorio/integrado.h"
typedef struct lss_h20_session lss_h20_session;
lss_h20_status lss_h20_session_create(lss_h20_session **);
void lss_h20_session_free(lss_h20_session *);
/* A caller supplies an independently identified predicate byte span for one
   signature. SIZE_MAX records a revision without a memory observation.
   An unresolved signature also records no observation. No automatic keys or
   truth judgments are inferred beyond the curated H19 signature. */
lss_h20_status lss_h20_commit(lss_h20_session *,const lss_h20_result *,uint32_t revision,
 size_t signature_index,size_t predicate_start,size_t predicate_end,int *stored);
/* Borrowed until session_free. */
const lss_memory *lss_h20_memory(const lss_h20_session *);
#endif
