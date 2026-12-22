# Independent R centroid and metric oracle. Run from project root.
args <- if (sys.nframe() == 0L) commandArgs(trailingOnly = TRUE) else character()
resultados <- if (length(args)) args[1] else "build-h11/results"
leer <- function(nombre) read.delim(file.path(resultados, nombre),
  sep = "\t", quote = "", check.names = FALSE, stringsAsFactors = FALSE,
  fileEncoding = "UTF-8")
train <- leer("features_train.tsv")
test <- leer("predicciones.tsv")
clases <- c("evidence", "process", "causality")
columnas <- paste0("x", 0:3)
stopifnot(nrow(train) > 0, nrow(test) > 0, all(clases %in% train$label),
          !anyDuplicated(test$id), all(test$gold %in% clases))
centros <- t(vapply(clases, function(k) colMeans(as.matrix(train[train$label == k, columnas, drop = FALSE])),
                    numeric(length(columnas))))
pred <- apply(as.matrix(test[, columnas, drop = FALSE]), 1, function(x) {
  distancias <- rowSums(sweep(centros, 2, x, "-")^2)
  clases[which.min(distancias)]
})
stopifnot(identical(unname(pred), as.character(test$C1)))
metricas <- leer("metricas.tsv")
for (config in paste0("C", 0:5)) {
  f1 <- vapply(clases, function(k) {
    tp <- sum(test$gold == k & test[[config]] == k)
    fp <- sum(test$gold != k & test[[config]] == k)
    fn <- sum(test$gold == k & test[[config]] != k)
    if (2 * tp + fp + fn == 0) 0 else 2 * tp / (2 * tp + fp + fn)
  }, numeric(1))
  esperado <- metricas[metricas$config == config, , drop = FALSE]
  stopifnot(nrow(esperado) == 1, abs(mean(f1) - esperado$macro_f1) < 1e-12,
            abs(mean(test$gold == test[[config]]) - esperado$accuracy) < 1e-12)
  cat(config, "| macro F1 R =", sprintf("%.6f", mean(f1)), "\n")
}
cat("LSS-H11 oráculo R de centroides PASS:", nrow(test), "casos\n")
