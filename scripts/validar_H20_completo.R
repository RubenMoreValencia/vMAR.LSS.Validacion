h20_validacion_completa <- function() {
 args <- commandArgs(trailingOnly=TRUE)
 base <- Sys.getenv("LSS_ROOT","/Users/rubenmorevalencia/Desktop/vMAR_LSS_Proyecto")
 run <- if(nzchar(Sys.getenv("LSS_H20_RUN")))Sys.getenv("LSS_H20_RUN") else
   if(length(args))args[1] else readLines(file.path(base,".h20-validation","latest.txt"),warn=FALSE)[1]
 run <- normalizePath(run,mustWork=TRUE)
 stopifnot(file.exists(file.path(run,"C_PASS.txt")))
 keys <- c("LSS_H20_RUN","LSS_H19_RUN","LSS_H18_RUN","LSS_H17_RUN")
 oldenv <- Sys.getenv(keys,unset=NA_character_);old <- getwd()
 state <- file.path(run,"H20_ULTIMO_ESTADO.txt");ok <- FALSE
 writeLines("IN_PROGRESS",state)
 on.exit({
  if(!ok)writeLines("FAIL",state)
  setwd(old)
  for(i in seq_along(keys)) {
   if(is.na(oldenv[i]))Sys.unsetenv(keys[i]) else do.call(Sys.setenv,as.list(setNames(oldenv[i],keys[i])))
  }
 },add=TRUE)
 Sys.setenv(LSS_H20_RUN=run,LSS_H19_RUN=run,LSS_H18_RUN=run,LSS_H17_RUN=run)
 source(file.path(run,"vMAR.LSS.Validacion","scripts","validar_H20.R"),local=new.env(parent=globalenv()))
 source(file.path(run,"vMAR.LSS.Multilingue","scripts","validar_H19_completo.R"),local=new.env(parent=globalenv()))
 writeLines("H20_C_R_REGRESIONES_H19_H18_H17_H16_H06_H15_H14_H13_H05_PASS",file.path(run,"H20_COMPLETO_PASS.txt"))
 writeLines("PASS",state);ok <- TRUE
 cat("H20 C + R + regresiones H19/H18/H17/H16/H06/H15/H14/H13/H05 PASS\n")
}
h20_validacion_completa()
