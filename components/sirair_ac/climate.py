import esphome.codegen as cg
from esphome.components import climate_ir

AUTO_LOAD = ["climate_ir"]

sirair_ac_ns = cg.esphome_ns.namespace("sirair_ac")
SirairAcClimate = sirair_ac_ns.class_("SirairAcClimate", climate_ir.ClimateIR)

CONFIG_SCHEMA = climate_ir.climate_ir_with_receiver_schema(SirairAcClimate)


async def to_code(config):
    await climate_ir.new_climate_ir(config)
