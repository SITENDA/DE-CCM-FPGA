# 2026-03-30T08:11:06.829483
import vitis

client = vitis.create_client()
client.set_workspace(path="de_cheb_chaos_uav_plan_multi_2-vitis")

platform = client.get_component(name="design_1_wrapper")
status = platform.build()

comp = client.get_component(name="app")
comp.build()

vitis.dispose()

