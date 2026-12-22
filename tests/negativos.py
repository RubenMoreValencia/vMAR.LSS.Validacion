import subprocess,sys
for data in ("", "1 1 3\n", "1 1 4\n9 0 0 0 0\n", "1 1 4\n0 nan 0 0 0\n",
             "1 1 4\n0 1 0 0 0\n0 0 0 0 0\n"):
    p=subprocess.run([sys.argv[1]],input=data,text=True,capture_output=True)
    if p.returncode==0: raise SystemExit("Entrada inválida aceptada")
print("Contratos negativos PASS")
