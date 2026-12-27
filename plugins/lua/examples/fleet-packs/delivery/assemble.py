# SPDX-License-Identifier: MIT
"""Combine one reviewed declaration and register_mod inventory outside the Mod."""
import argparse,json,subprocess,sys,tempfile
from pathlib import Path
def assemble(register,base,rule,mod,out):
    spec=json.loads(rule.read_bytes())
    if spec["folder"]!=mod.name or out.resolve().is_relative_to(mod.resolve()):
        raise ValueError("declaration and resource root mismatch")
    with tempfile.TemporaryDirectory(dir=out.parent) as temp:
        target=Path(temp)/"profile.json"
        subprocess.run([sys.executable,"-B",register,base,mod,target],check=True)
        profile=json.loads(target.read_bytes())
        if "mis/main.lua" not in profile["mod_resources"]["files"]:
            raise ValueError("missing mis/main.lua")
        profile["script_delivery"]=spec
        with out.open("x",encoding="utf8",newline="\n") as f:
            json.dump(profile,f,indent=2,ensure_ascii=False)
            f.write("\n")
if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    for key in ("register","base","rule","mod","out"):p.add_argument(key,type=Path)
    assemble(**vars(p.parse_args()))
