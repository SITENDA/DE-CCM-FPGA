# 2026-01-02T12:26:45.782415
import vitis

client = vitis.create_client()
client.set_workspace(path="de_cheb_chaos_fpga_double-vitis")

vitis.dispose()

