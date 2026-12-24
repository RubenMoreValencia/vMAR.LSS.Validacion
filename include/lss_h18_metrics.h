#ifndef LSS_H18_METRICS_H
#define LSS_H18_METRICS_H
#include "vmar_lss_expansion/curacion.h"
typedef struct {
 size_t selections,accepted,rejected,deferred,reopened,positive,negative;
 uint64_t estimated,actual;
} lss_h18_metrics;
/* Validate the event sequence and summarize it. Counts are event counts,
   including repeated reviews after reopening. Output unchanged on failure. */
int lss_h18_audit(const lss_cur_event *,size_t,lss_h18_metrics *);
#endif
