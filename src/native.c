#include <vmar_prototypes/prototypes.h>
#include <vmar_mlp/mlp.h>
#include <vmar_ml/metrics.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* Bounded experiment transport: n_train n_test dimension, then label and features per row. */
enum { MAX_ROWS=512, DIM=4, K=3, H=8 };
int main(int argc, char **argv) {
    size_t n,m,d;
    unsigned long long seed=42;
    if(argc==2) {
        char *end=NULL;
        seed=strtoull(argv[1], &end, 10);
        if(!end || *end) return 2;
    } else if(argc!=1) return 2;
    if(scanf("%zu%zu%zu",&n,&m,&d)!=3 || !n || !m || n>MAX_ROWS || m>MAX_ROWS || d!=DIM) return 2;
    double x[MAX_ROWS*DIM], q[MAX_ROWS*DIM], y[MAX_ROWS*K]={0};
    uint32_t labels[MAX_ROWS], ids[K]={0,1,2};
    for(size_t i=0;i<n+m;i++){
        unsigned label;
        if(scanf("%u",&label)!=1 || label>=K) return 2;
        if(i<n){labels[i]=label; y[i*K+label]=1;}
        for(size_t j=0;j<d;j++){
            double v;
            if(scanf("%lf",&v)!=1 || !isfinite(v)) return 2;
            if(i<n) x[i*d+j]=v; else q[(i-n)*d+j]=v;
        }
    }
    const char *schema="lss.intent.cues.v1";
    vmar_proto_config cfg={sizeof(cfg),d,K,ids,schema,1.0};
    vmar_proto_dataset_view train={sizeof(train),x,labels,n,d,d,schema};
    vmar_proto_model *proto=NULL;
    if(vmar_proto_fit_new(&cfg,&train,&proto)!=VMAR_PROTO_OK) return 3;
    double distances[MAX_ROWS*K], scores[MAX_ROWS*K], norm[MAX_ROWS*K], work[3*MAX_ROWS*K];
    uint32_t pred[MAX_ROWS]; unsigned char ties[MAX_ROWS];
    vmar_proto_matrix_view query={sizeof(query),q,m,d,d,schema};
    vmar_proto_output_view out={sizeof(out),distances,scores,norm,pred,ties,MAX_ROWS*K,MAX_ROWS};
    if(vmar_proto_predict_batch(proto,&query,&out,work,3*MAX_ROWS*K)!=VMAR_PROTO_OK){
        vmar_proto_model_destroy(proto); return 3;
    }
    size_t widths[]={DIM,H,K};
    vmar_activation acts[]={VMAR_ACT_TANH,VMAR_ACT_SIGMOID};
    vmar_mlp_model *net=vmar_mlp_create(widths,3,acts,seed);
    if(!net){vmar_proto_model_destroy(proto); return 4;}
    size_t p=vmar_mlp_parameter_count(net);
    double *grad=calloc(p,sizeof(double)), loss=0, gn=0, initial=0;
    if(!grad) {vmar_mlp_free(net); vmar_proto_model_destroy(proto); return 4;}
    int rc=0;
    if(vmar_mlp_loss_gradient(net,x,y,n,&initial,grad)!=VMAR_OK) rc=4;
    for(size_t step=0; !rc && step<300;step++)
        if(vmar_mlp_step(net,x,y,n,VMAR_EULER,(double)step*0.1,0.1,1.0)!=VMAR_OK) rc=4;
    if(!rc && (vmar_mlp_loss_gradient(net,x,y,n,&loss,grad)!=VMAR_OK ||
       vmar_ml_norm2(grad,p,&gn)!=VMAR_ML_OK)) rc=4;
    if(!rc) {
        printf("META %.17g %.17g %.17g\n",initial,loss,gn);
        for(size_t i=0;i<m;i++){
            double z[K];
            if(vmar_mlp_predict(net,q+i*d,z)!=VMAR_OK){rc=4; break;}
            size_t best=0;
            for(size_t j=1;j<K;j++) if(z[j]>z[best]) best=j;
            printf("P %zu %u %u %u\n",i,pred[i],(unsigned)best,(unsigned)ties[i]);
        }
    }
    free(grad); vmar_mlp_free(net); vmar_proto_model_destroy(proto);
    return rc;
}
