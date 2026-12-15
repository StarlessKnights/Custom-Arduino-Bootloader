Import("env")

import os


project_dir = env.subst("$PROJECT_DIR")
build_dir = env.subst("$BUILD_DIR")
framework_dir = env.PioPlatform().get_package_dir("framework-arduinorenesas-uno")
variant_dir = os.path.join(framework_dir, "variants", "UNOWIFIR4")
includes_dir = os.path.join(variant_dir, "includes")
experiment_dir = os.path.join(project_dir, "experiments", "fsp_v4_0_0", "r_flash_lp")
object_dir = os.path.join(build_dir, "fsp_v4_0_0_code_flash_experiment")
os.makedirs(object_dir, exist_ok=True)

# Clone the fully configured Arduino/FSP environment, then prepend the local
# config directory only for this one object. No global macro or include path is
# changed, and this object is an opt-in target rather than a boot-manager input.
driver_env = env.Clone()
driver_env.Prepend(CPPPATH=[os.path.join(experiment_dir, "config")])
driver_env.Append(CCFLAGS=["-H"])

source = os.path.join(experiment_dir, "r_flash_lp.c")
object_file = os.path.join(object_dir, "r_flash_lp.o")
driver_object = driver_env.Object(target=object_file, source=source)
env.AlwaysBuild(driver_object)

env.Alias("flash_lp_experiment", driver_object)
