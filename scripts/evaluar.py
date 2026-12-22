#!/usr/bin/env python3
"""Bounded intent experiment. Features are fixed before evaluation."""
import argparse, csv, json, math, subprocess, time
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
LABELS = ["evidence", "process", "causality"]
SCHEMA = "lss.intent.cues.v1"
def features(q):
    words = q.lower().replace("?", "").replace(".", "").split()
    return [min(3, sum(w in {"evidence", "proof", "support"} for w in words)),
            min(3, sum(w in {"how", "mechanism", "procedure", "process"} for w in words)),
            min(3, sum(w in {"why", "cause", "reason"} for w in words)),
            min(3, sum(w in {"what", "which", "explain", "describe", "can"} for w in words))]
def metrics(gold, pred):
    per = {}
    for label in LABELS:
        tp=sum(a==label and b==label for a,b in zip(gold,pred))
        fp=sum(a!=label and b==label for a,b in zip(gold,pred))
        fn=sum(a==label and b!=label for a,b in zip(gold,pred))
        p=tp/(tp+fp) if tp+fp else 0
        r=tp/(tp+fn) if tp+fn else 0
        per[label]={"tp":tp,"fp":fp,"fn":fn,"precision":p,"recall":r,"f1":2*p*r/(p+r) if p+r else 0}
    return {"accuracy":sum(a==b for a,b in zip(gold,pred))/len(gold),
            "macro_f1":sum(x["f1"] for x in per.values())/len(LABELS),"classes":per}
def run():
    ap=argparse.ArgumentParser()
    ap.add_argument("--native",required=True); ap.add_argument("--english",required=True)
    ap.add_argument("--output",required=True); args=ap.parse_args()
    with (ROOT/"data/intent.tsv").open(encoding="utf-8") as f:
        rows=list(csv.DictReader(f,delimiter="\t"))
    if len({r["id"] for r in rows})!=len(rows): raise ValueError("duplicate id")
    groups={}
    for r in rows:
        if r["label"] not in LABELS or r["split"] not in ("train","validation","test"): raise ValueError("invalid row")
        if groups.setdefault(r["group"],r["split"])!=r["split"]: raise ValueError("group leakage")
        r["x"]=features(r["question"])
    train=[r for r in rows if r["split"]=="train"]
    test=[r for r in rows if r["split"]=="test"]
    if not train or not test: raise ValueError("empty partition")
    out=Path(args.output); out.mkdir(parents=True,exist_ok=True)
    payload=f"{len(train)} {len(test)} 4\n"+"".join(
        f'{LABELS.index(r["label"])} '+ " ".join(map(str,r["x"]))+"\n" for r in train+test)
    start=time.perf_counter()
    p=subprocess.run([args.native,"42"],input=payload,text=True,capture_output=True,check=True)
    native_seconds=time.perf_counter()-start
    lines=p.stdout.splitlines(); meta=lines[0].split()
    if len(meta)!=4 or meta[0]!="META": raise ValueError("invalid native metadata")
    initial,loss,gradient=map(float,meta[1:])
    if not all(map(math.isfinite,(initial,loss,gradient))): raise ValueError("nonfinite")
    preds={}
    for line in lines[1:]:
        tag,i,pr,ml,tie=line.split()
        i,pr,ml,tie=map(int,(i,pr,ml,tie))
        if tag!="P" or i in preds or not 0<=i<len(test) or pr not in range(3) or ml not in range(3):
            raise ValueError("invalid native prediction")
        preds[i]=(LABELS[pr],LABELS[ml],tie)
    if len(preds)!=len(test): raise ValueError("missing predictions")
    audit=[]; start=time.perf_counter()
    for i,r in enumerate(test):
        # Source is deliberately empty of facts beyond the question. EN classifier uses question.
        raw=subprocess.check_output([args.english,r["question"],r["question"]],text=True)
        c0=json.loads(raw)["intent"]
        pr,ml,tie=preds[i]
        audit.append({"id":r["id"],"gold":r["label"],"C0":c0,"C1":pr,"C2":ml,
                      "C3":c0 if c0 in LABELS else pr,
                      "C4":c0 if c0 in LABELS else ml,"C5":c0 if c0 in LABELS else ml,"prototype_tie":tie,
                      **{f"x{j}":v for j,v in enumerate(r["x"])}})
    english_seconds=time.perf_counter()-start
    gold=[r["gold"] for r in audit]
    results={c:metrics(gold,[r[c] for r in audit]) for c in ("C0","C1","C2","C3","C4","C5")}
    with (out/"predicciones.tsv").open("w",encoding="utf-8",newline="") as f:
        w=csv.DictWriter(f,fieldnames=list(audit[0]),delimiter="\t"); w.writeheader(); w.writerows(audit)
    report={"schema":SCHEMA,"seed":42,"train":len(train),"test":len(test),
            "validation":sum(r["split"]=="validation" for r in rows),
            "validation_used_for_tuning":False,"metrics":results,
            "native_training":{"initial_mse":initial,"final_mse":loss,"gradient_norm_vmar_ml":gradient},
            "timing_seconds":{"native_fit_and_predict":native_seconds,"english_subprocesses":english_seconds},
            "C5":"C4 with vMAR.ML gradient norm observation; no control policy evaluated",
            "limitations":["Synthetic small pilot; no generalization claim","Fixed cue features overlap with rule vocabulary",
                           "One seed; validation reserved, no tuning","C3/C4 use rules when in task label set, otherwise learned fallback"]}
    # Repeat the native MLP with fixed seeds; retain the same held-out documents.
    seed_results = {"42": {"metrics": results["C2"], "final_mse": loss}}
    for seed in (43, 44):
        repeat = subprocess.run([args.native, str(seed)], input=payload, text=True,
                                capture_output=True, check=True).stdout.splitlines()
        head = repeat[0].split()
        if len(head) != 4 or head[0] != "META": raise ValueError("invalid repeat metadata")
        repeat_pred = {}
        for line in repeat[1:]:
            tag, i, pr, ml, tie = line.split()
            i, ml = int(i), int(ml)
            if tag != "P" or i in repeat_pred or ml not in range(3): raise ValueError("invalid repeat")
            repeat_pred[i] = LABELS[ml]
        if set(repeat_pred) != set(range(len(test))): raise ValueError("incomplete repeat")
        seed_results[str(seed)] = {"metrics": metrics(gold, [repeat_pred[i] for i in range(len(test))]),
                                   "final_mse": float(head[2])}
    report["mlp_seeds"] = seed_results
    report["limitations"][2] = "Three fixed seeds; validation reserved, no tuning"
    with (out/"metricas.tsv").open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        w.writerow(["config", "accuracy", "macro_f1"])
        for c, v in results.items(): w.writerow([c, v["accuracy"], v["macro_f1"]])
    (out/"informe.json").write_text(json.dumps(report,indent=2,ensure_ascii=False),encoding="utf-8")
    with (out/"features_train.tsv").open("w",encoding="utf-8",newline="") as f:
        w=csv.writer(f,delimiter="\t"); w.writerow(["label","x0","x1","x2","x3"])
        for r in train: w.writerow([r["label"],*r["x"]])
    for c,v in results.items(): print(f'{c}: accuracy={v["accuracy"]:.3f} macroF1={v["macro_f1"]:.3f}')
    print("LSS-H11 integrated PASS; results:",out)
if __name__=="__main__": run()
