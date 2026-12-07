"""Run with Vitis 2026.1: vitis -s /path/to/SOFT/src/rebuild.py."""
import json
import os
from pathlib import Path
import shutil
import zipfile
import vitis

package = Path(__file__).resolve().parents[1]
workspace = Path(os.environ.get('SOFT_WORKSPACE', str(package / 'outputs' / 'ws'))).resolve()
if len(str(workspace)) > 75:
    raise RuntimeError('Windows build path too long. Set SOFT_WORKSPACE to a short new path, for example E:/soft_ws1.')
if (workspace / 'mlp_soft').exists() or ((workspace / 'lab2_section5_platform').exists() and os.environ.get('SOFT_RESUME') != '1'):
    raise RuntimeError('Use a fresh SOFT_WORKSPACE; existing projects will not be overwritten.')
workspace.mkdir(parents=True, exist_ok=True)
repository = workspace / 'platform_repository'
with zipfile.ZipFile(package / 'platform' / 'platform_export.zip') as archive:
    for member in archive.namelist():
        if not (repository / member).resolve().is_relative_to(repository.resolve()):
            raise RuntimeError('Archive path outside destination')
    archive.extractall(repository)
hardware = repository / 'lab2_section5_platform' / 'hw' / 'Zynq_CPU_lab2section5_wrapper.xsa'
client = vitis.create_client()
client.update_workspace(path=str(workspace))
if not (workspace / 'lab2_section5_platform').exists():
    platform = client.create_platform_component(
        name='lab2_section5_platform', hw_design=str(hardware),
        os='standalone', cpu='ps7_cortexa9_0', domain_name='standalone_ps7_cortexa9_0')
    platform.build()
xpfm = workspace / 'lab2_section5_platform' / 'export' / 'lab2_section5_platform' / 'lab2_section5_platform.xpfm'
if not xpfm.is_file():
    raise RuntimeError('Platform build failed; inspect the new platform logs before creating the application.')
app = client.create_app_component(name='mlp_soft', platform=str(xpfm),
                                  domain='standalone_ps7_cortexa9_0', template='empty_application')
names = ['main.c', 'mlp_soft.c', 'mlp_soft.h', 'soft_model.h', 'uart_protocol.c', 'uart_protocol.h']
app.import_files(from_loc=str(package / 'src'), files=names, dest_dir_in_cmp='src')
source = workspace / 'mlp_soft' / 'src'
for name in ['UserConfig.cmake', 'lscript.ld']:
    shutil.copy2(package / 'src' / 'vitis' / name, source / name)
app.build()
elf = workspace / 'mlp_soft' / 'build' / 'mlp_soft.elf'
if not elf.is_file():
    raise RuntimeError('Application build did not produce an ELF')
launch = json.loads((package / 'src' / 'vitis' / 'launch.example.json').read_text())
launch['configurations'][0]['targetSetup']['zynqInitialization']['isFsbl'] = True
(workspace / 'mlp_soft' / '_ide' / 'launch.json').write_text(json.dumps(launch, indent=2) + '\n')
print('SOFT_REBUILD_OK:', elf)
vitis.dispose()
