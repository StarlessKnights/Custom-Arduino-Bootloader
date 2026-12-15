Import("env")

# The renesas-ra platform's _bare.py unconditionally adds --specs=nosys.specs and
# LIBS=[c, gcc, m, stdc++]. Also, PIO routes -nostdlib/-nostartfiles from build_flags
# to CCFLAGS only. Fix up the link step here.
env.Replace(LIBS=[])
env.Append(LINKFLAGS=["-nostdlib", "-nostartfiles"])

flags = [f for f in env["LINKFLAGS"] if f != "--specs=nosys.specs"]

env.Replace(LINKFLAGS=flags)
