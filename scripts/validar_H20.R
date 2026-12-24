run <- Sys.getenv("LSS_H20_RUN")
stopifnot(nzchar(run),file.exists(file.path(run,"C_PASS.txt")))
exe <- file.path(run,"build-h17","lss_h20_eval")
pilot <- file.path(run,"vMAR.LSS.Validacion","data","h20")
external <- Sys.getenv("LSS_H20_CORPUS_DIR")
folder <- if(nzchar(external))normalizePath(external,mustWork=TRUE) else pilot
is_pilot <- !nzchar(external)
es <- file.path(run,"vMAR.LSS.ES","resources","es")
input <- file.path(folder,"corpus.tsv"); reference <- file.path(folder,"referencia.tsv")
d <- read.delim(input,stringsAsFactors=FALSE,check.names=FALSE,fileEncoding="UTF-8",quote="",comment.char="")
g <- read.delim(reference,stringsAsFactors=FALSE,check.names=FALSE,fileEncoding="UTF-8",quote="",comment.char="")
stopifnot(!anyDuplicated(d$case),!anyDuplicated(g$case),setequal(d$case,g$case))
export <- file.path(run,"H20_OBSERVATORIO_JSON")
dir.create(export,showWarnings=FALSE)
integrated <- file.path(run,"H20_INTEGRADO_JSON")
dir.create(integrated,showWarnings=FALSE)
err <- tempfile()
lines <- system2(exe,c(shQuote(es),shQuote(input),shQuote(export),shQuote(integrated)),stdout=TRUE,stderr=err)
if(!is.null(attr(lines,"status")))stop(paste(readLines(err,warn=FALSE),collapse="\n"))
unlink(err)
rows <- strsplit(lines,"\t",fixed=TRUE)
take <- function(type)Filter(function(x)x[1]==type,rows)
ds <- take("D");ss <- take("S");ps <- take("P");ms <- take("M")
stopifnot(length(ds)==nrow(d),length(ms)==1,all(lengths(ds)==19),
          all(lengths(ss)==12),all(lengths(ps)==3),length(ms[[1]])==4)
docs <- do.call(rbind,ds)
colnames(docs) <- c("kind","case","doc","lang","revision","profile","bytes","fingerprint",
 "cpu_ms","tokens","dependencies","relations","mapped","unresolved","obs","evidence","selected",
 "transformations","stored")
docs <- as.data.frame(docs,stringsAsFactors=FALSE)
stopifnot(identical(as.character(docs$case),as.character(d$case)),
 all(docs$doc==d$doc),all(docs$lang==d$lang),all(as.numeric(docs$revision)==d$revision),
 all(as.numeric(docs$bytes)==nchar(enc2utf8(d$source),type="bytes")),
 all(grepl("^[0-9a-f]{16}$",docs$fingerprint)),
 all(as.numeric(docs$cpu_ms)>=0),all(as.integer(docs$obs)==as.integer(d$lang=="es")))
sig <- data.frame(case=character(),index=integer(),subject=character(),relation=character(),
                  object=character(),polarity=character(),modality=character(),
                  producer=character(),start=integer(),end=integer(),resolved=integer())
if(length(ss)) {
  sig <- as.data.frame(do.call(rbind,ss),stringsAsFactors=FALSE)
  names(sig) <- c("kind","case","index","subject","relation","object","polarity",
                  "modality","producer","start","end","resolved")
  sig$index <- as.integer(sig$index);sig$start <- as.integer(sig$start)
  sig$end <- as.integer(sig$end);sig$resolved <- as.integer(sig$resolved)
  stopifnot(all(sig$case %in% d$case),all(sig$resolved %in% 0:1))
  for(i in seq_len(nrow(sig))) {
    j <- match(sig$case[i],d$case);raw <- charToRaw(enc2utf8(d$source[j]))
    a <- sig$start[i];b <- sig$end[i]
    stopifnot(a>=0,b>=a,b<=length(raw))
    if(sig$resolved[i]==1L) {
      stopifnot(b>a,all(sig[i,c("subject","relation","object")]!="-"))
      fragment <- rawToChar(raw[seq.int(a+1L,b)])
      stopifnot(!is.na(iconv(fragment,from="UTF-8",to="UTF-8",sub=NA)))
    }
  }
}
# Independently reconstruct the H16 active-revision disagreement pairs.
anchors <- list()
for(i in seq_len(nrow(d))) {
  idx <- if(d$anchor[i]=="-") -1L else as.integer(d$anchor[i])
  stopifnot(!is.na(idx),idx>=-1L)
  z <- sig[sig$case==d$case[i] & sig$index==idx & sig$resolved==1L,,drop=FALSE]
  want <- idx>=0L && nrow(z)==1
  stopifnot(as.integer(docs$stored[i])==as.integer(want))
  if(want) {
    stopifnot(d$pred_start[i]>=z$start,d$pred_end[i]<=z$end,d$pred_start[i]<d$pred_end[i])
    if(d$revision[i]==max(d$revision[d$doc==d$doc[i]]) && z$modality=="asserted")
      anchors[[length(anchors)+1L]] <- cbind(z,doc=d$doc[i],revision=d$revision[i])
  }
}
expected <- character()
if(length(anchors)>1) for(i in seq_along(anchors)) for(j in seq_len(i-1L)) {
  a<-anchors[[i]];b<-anchors[[j]]
  if(a$doc!=b$doc && a$subject==b$subject && a$relation==b$relation &&
     a$object==b$object && a$polarity!=b$polarity)
    expected <- c(expected,paste(sort(c(a$case,b$case)),collapse="|"))
}
actual <- if(length(ps))vapply(ps,function(p)paste(sort(p[2:3]),collapse="|"),character(1)) else character()
stopifnot(identical(sort(expected),sort(actual)),as.integer(ms[[1]][2])==nrow(d),
          as.integer(ms[[1]][3])==sum(as.integer(docs$stored)),
          as.integer(ms[[1]][4])==length(actual))
if(is_pilot)stopifnot("c01|c02" %in% actual)
# Gold is loaded by R only. It never enters the C analysis executable.
key <- function(x)paste(x$subject,x$relation,x$object,x$polarity,x$modality,sep="|")
sc <- list()
for(i in seq_len(nrow(d))) {
  ref <- g$relations[match(d$case[i],g$case)]
  gold <- if(ref=="-")character() else strsplit(ref,";",fixed=TRUE)[[1]]
  z <- sig[sig$case==d$case[i]&sig$resolved==1L,,drop=FALSE]
  pred <- if(nrow(z))key(z) else character()
  keys <- union(gold,pred)
  tp <- if(length(keys))sum(pmin(tabulate(match(gold,keys),length(keys)),
                                tabulate(match(pred,keys),length(keys)))) else 0L
  sc[[i]] <- data.frame(case=d$case[i],lang=d$lang[i],tp=tp,fp=length(pred)-tp,
                         fn=length(gold)-tp,unresolved=as.integer(docs$unresolved[i]))
}
cases <- do.call(rbind,sc)
# Basic contract anchors. Pilot quality remains reported, including omissions.
if(is_pilot)stopifnot(cases$tp[cases$case=="c01"]==1,cases$tp[cases$case=="c02"]==1,
          cases$tp[cases$case=="c09"]==0)
div <- function(a,b)if(b)a/b else NA_real_
metrics <- do.call(rbind,lapply(split(cases,cases$lang),function(x){
 tp<-sum(x$tp);fp<-sum(x$fp);fn<-sum(x$fn)
 data.frame(lang=x$lang[1],cases=nrow(x),tp=tp,fp=fp,fn=fn,unresolved=sum(x$unresolved),
            precision=div(tp,tp+fp),recall=div(tp,tp+fn),f1=div(2*tp,2*tp+fp+fn))
}))
cost <- do.call(rbind,lapply(split(docs,docs$lang),function(x){
 t<-as.numeric(x$cpu_ms)
 data.frame(lang=x$lang[1],cases=nrow(x),bytes=sum(as.numeric(x$bytes)),
            cpu_total_ms=sum(t),cpu_median_ms=median(t),cpu_p95_ms=as.numeric(quantile(t,.95)))
}))
# Reject an invalid revision without accepting a partial batch.
bad <- rbind(d[1,,drop=FALSE],d[1,,drop=FALSE])
bad$case <- c("check_first","check_duplicate")
tmp <- tempfile(fileext=".tsv");tmpdir <- tempfile();dir.create(tmpdir)
write.table(bad,tmp,sep="\t",quote=FALSE,row.names=FALSE)
status <- suppressWarnings(system2(exe,c(shQuote(es),shQuote(tmp),shQuote(tmpdir),shQuote(tmpdir)),
                                   stdout=FALSE,stderr=FALSE))
unlink(c(tmp,tmpdir),recursive=TRUE);stopifnot(status!=0L)
stopifnot(all(file.exists(file.path(export,paste0(d$case[d$lang=="es"],".json")))),
          all(file.exists(file.path(integrated,paste0(d$case,".json")))))
for(i in seq_len(nrow(d))) {
  json <- paste(readLines(file.path(integrated,paste0(d$case[i],".json")),warn=FALSE,
                          encoding="UTF-8"),collapse="\n")
  stopifnot(grepl('"schema":"lss.h20.integrated.v1"',json,fixed=TRUE),
            grepl(paste0('"document":"',d$doc[i],'"'),json,fixed=TRUE))
}
write.table(docs,file.path(run,"H20_TRAZA.tsv"),sep="\t",quote=FALSE,row.names=FALSE)
write.table(sig,file.path(run,"H20_FIRMAS.tsv"),sep="\t",quote=FALSE,row.names=FALSE)
write.csv(cases,file.path(run,"H20_CASOS.csv"),row.names=FALSE)
write.csv(metrics,file.path(run,"H20_METRICAS.csv"),row.names=FALSE)
write.csv(cost,file.path(run,"H20_COSTES.csv"),row.names=FALSE)
write.csv(data.frame(left_right=actual),file.path(run,"H20_DESACUERDOS.csv"),row.names=FALSE)
write.csv(data.frame(file=c("corpus.tsv","referencia.tsv"),
  md5=unname(tools::md5sum(c(input,reference)))),file.path(run,"H20_CORPUS_HUELLAS.csv"),row.names=FALSE)
sha <- system2("shasum",c("-a","256",shQuote(input),shQuote(reference)),stdout=TRUE)
stopifnot(is.null(attr(sha,"status")),length(sha)==2)
writeLines(sha,file.path(run,"H20_CORPUS_SHA256SUMS.txt"))
print(metrics);print(cost)
cat("H20 memoria, procedencia e interoperabilidad PASS | desacuerdos",length(actual),"\n")
writeLines(c("H20_R_PASS",paste("R",getRversion()),R.version$platform),file.path(run,"H20_R_PASS.txt"))
cat("LSS-H20 R PASS\n")
