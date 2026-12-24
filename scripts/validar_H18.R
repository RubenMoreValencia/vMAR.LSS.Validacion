run <- Sys.getenv("LSS_H18_RUN")
stopifnot(nzchar(run),file.exists(file.path(run,"C_PASS.txt")))
exe <- file.path(run,"build-h17","lss_h18_eval")
folder <- file.path(run,"vMAR.LSS.Validacion","data","h18")
poolfile <- file.path(folder,"pool.tsv")
goldfile <- file.path(folder,"revisiones_simuladas.tsv")
stopifnot(file.exists(exe),file.exists(poolfile),file.exists(goldfile))
pool <- read.delim(poolfile,stringsAsFactors=FALSE)
gold <- read.delim(goldfile,stringsAsFactors=FALSE)
stopifnot(!anyDuplicated(pool$id),!anyDuplicated(gold$id),all(pool$partition=="acquisition"))
execute <- function(policy,budget,limit,goldpath=goldfile,poolpath=poolfile,ok=TRUE) {
  out <- tempfile(); err <- tempfile(); summary <- tempfile()
  on.exit(unlink(c(out,err,summary)))
  status <- system2(exe,c(shQuote(poolpath),shQuote(goldpath),policy,as.character(budget),
                          as.character(limit),shQuote(summary)),stdout=out,stderr=err)
  if(!ok){stopifnot(status!=0L);return(invisible(NULL))}
  if(status!=0L)stop(paste(readLines(err,warn=FALSE),collapse="\n"))
  list(events=read.delim(out,stringsAsFactors=FALSE),
       summary=read.delim(summary,stringsAsFactors=FALSE))
}
# Independent selection oracle. Gold labels are deliberately absent here.
select_oracle <- function(policy,budget,limit) {
  chosen <- integer(); pending <- seq_len(nrow(pool)); spent <- 0
  while(length(chosen)<limit && length(pending)) {
    avail <- pending[pool$cost[pending]<=budget-spent]
    if(!length(avail))break
    u <- ifelse(pool$scope[avail]==0 | pool$conflict[avail]==1,1,1-abs(2*pool$score[avail]-1))
    div <- rep(1,length(avail))
    if(length(chosen)) for(k in seq_along(avail)) {
      f <- as.numeric(unlist(pool[avail[k],paste0("f",0:3)]))
      div[k] <- min(sapply(chosen,function(i) sqrt(mean((f-as.numeric(unlist(pool[i,paste0("f",0:3)])))^2))))
    }
    pri <- (.7*u+.3*div)/pool$cost[avail]
    k <- if(policy=="fifo") 1L else order(-pri,pool$id[avail],method="radix")[1]
    chosen <- c(chosen,avail[k]);spent <- spent+pool$cost[avail[k]]
    pending <- setdiff(pending,avail[k])
  }
  chosen
}
check <- function(result,policy,budget,limit) {
  e <- result$events; s <- result$summary
  chosen <- select_oracle(policy,budget,limit)
  selections <- e[e$kind==0,]; reviews <- e[e$kind==1,]
  stopifnot(identical(as.character(selections$id),as.character(pool$id[chosen])),
    nrow(e)==2*length(chosen),all(e$sequence==seq_len(nrow(e))),
    all(selections$revision==1),all(selections$state==1),all(selections$label==-1),
    all(reviews$revision==2),identical(as.character(reviews$id),as.character(selections$id)),
    sum(selections$estimate)<=budget,all(selections$actual==0),
    all(e$source_revision==1),all(e$end>e$start))
  g <- gold[match(reviews$id,gold$id),]
  states <- match(g$action,c("accept","reject","defer"))+1L
  stopifnot(all(reviews$state==states),all(reviews$label==g$label),all(reviews$actual==g$cost),
    s$selections==nrow(selections),s$accepted==sum(states==2),s$rejected==sum(states==3),
    s$deferred==sum(states==4),s$positive==sum(g$label==1),s$negative==sum(g$label==0),
    s$estimated==sum(selections$estimate),s$actual==sum(reviews$actual))
  # Independently verify each priority and its recorded components.
  prior <- integer()
  for(j in seq_len(nrow(selections))) {
    i <- match(selections$id[j],pool$id)
    u <- if(pool$scope[i]==0||pool$conflict[i]==1) 1 else 1-abs(2*pool$score[i]-1)
    f <- as.numeric(unlist(pool[i,paste0("f",0:3)]))
    d <- if(!length(prior)) 1 else min(sapply(prior,function(k)
      sqrt(mean((f-as.numeric(unlist(pool[k,paste0("f",0:3)])))^2))))
    stopifnot(abs(selections$uncertainty[j]-u)<1e-12,abs(selections$diversity[j]-d)<1e-12,
      abs(selections$priority[j]-(.7*u+.3*d)/pool$cost[i])<1e-12)
    prior <- c(prior,i)
  }
  invisible(TRUE)
}
summaries <- list()
for(policy in c("active","fifo")) {
  z <- execute(policy,18,8);check(z,policy,18,8)
  stopifnot(identical(z,execute(policy,18,8)))
  summaries[[policy]] <- cbind(policy=policy,z$summary)
  write.table(z$events,file.path(run,paste0("H18_AUDIT_",toupper(policy),".tsv")),
              sep="\t",quote=FALSE,row.names=FALSE)
  accepted <- z$events[z$events$kind==1 & z$events$state==2,]
  curated <- merge(accepted,pool,by="id",suffixes=c("_event","_pool"),sort=FALSE)
  write.table(curated,file.path(run,paste0("H18_CORPUS_CURADO_",toupper(policy),".tsv")),
              sep="\t",quote=FALSE,row.names=FALSE)
  cat("H18",policy,"seleccion, costes y auditoria PASS\n")
}
# Altering simulated human decisions cannot alter the selection.
alt <- gold;alt$action <- "accept";alt$label <- 1L
tmp <- tempfile(fileext=".tsv");write.table(alt,tmp,sep="\t",quote=FALSE,row.names=FALSE)
a <- execute("active",18,8,goldpath=tmp);b <- execute("active",18,8)
stopifnot(identical(a$events[a$events$kind==0,],b$events[b$events$kind==0,]))
unlink(tmp)
bad <- pool;bad$partition[1] <- "test"
tmp <- tempfile(fileext=".tsv");write.table(bad,tmp,sep="\t",quote=FALSE,row.names=FALSE)
execute("active",18,8,poolpath=tmp,ok=FALSE);unlink(tmp)
cat("H18 etiquetas aisladas y particion test rechazada PASS\n")
m <- do.call(rbind,summaries);m$rendimiento <- m$accepted/m$selections
m$coste_por_aceptada <- ifelse(m$accepted>0,m$actual/m$accepted,NA_real_)
write.csv(m,file.path(run,"H18_METRICAS_CURACION.csv"),row.names=FALSE)
print(m)
writeLines(c("H18_R_PASS",paste("R",getRversion()),R.version$platform),file.path(run,"H18_R_PASS.txt"))
cat("LSS-H18 R PASS\n")
