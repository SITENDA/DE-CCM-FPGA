# 2025-12-23T13:11:56.476695
import vitis

client = vitis.create_client()
client.set_workspace(path="de_cheb_chaos_fpga_double-vitis")

platform = client.create_platform_component(name = "design_1_wrapper",hw_design = "$COMPONENT_LOCATION/../design_1_wrapper.xsa",os = "standalone",cpu = "psu_cortexa53_0",domain_name = "standalone_psu_cortexa53_0")

platform = client.get_component(name="design_1_wrapper")
domain = platform.get_domain(name="standalone_psu_cortexa53_0")

status = domain.set_lib(lib_name="xilffs", path="/tools/Xilinx/Vitis/2024.2/data/embeddedsw/lib/sw_services/xilffs_v5_3")

status = platform.build()

comp = client.create_app_component(name="app_1",platform = "$COMPONENT_LOCATION/../design_1_wrapper/export/design_1_wrapper/design_1_wrapper.xpfm",domain = "standalone_psu_cortexa53_0",template = "hello_world")

status = platform.build()

comp = client.get_component(name="app_1")
comp.build()

status = platform.build()

comp.build()

vitis.dispose()

