# The COMIC art style's guitar (PR7-I 0.9.0), exec'd by guitar3d.py when GUITAR_STYLE=comic: the same guitar
# re-dressed as a painted poster's: binding, frets and hardware in polished copper-orange metal (inside the family's
# hues), lit by a warm key from the top right and a pink rim from the left. Every light lights the guitar only (light
# linking), so the floor stays Tron black: finish.py redraws the grid in ink. Uses guitar3d.py's names (srgb, setin,
# light, world).
GOLD, RIMC, SKY = srgb("e8903c"), srgb("ff4a7a"), srgb("2a0810")

def metal(m, colour, rough=0.22, glow=0.0):
    nt = m.node_tree
    nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    b = nt.nodes.new("ShaderNodeBsdfPrincipled")
    b.inputs["Base Color"].default_value = colour
    b.inputs["Metallic"].default_value = 1.0
    b.inputs["Roughness"].default_value = rough
    if glow:
        setin(b, ("Emission Color", "Emission"), colour)
        setin(b, ("Emission Strength",), glow)
    nt.links.new(b.outputs["BSDF"], out.inputs["Surface"])

mats = bpy.data.materials
metal(mats["neon edge"], GOLD, 0.18, 0.25)
metal(mats["neon soft"], GOLD, 0.2, 0.2)
metal(mats["black chrome"], GOLD, 0.2)
metal(mats["pole pieces"], GOLD, 0.15)
metal(mats["fret glow"], GOLD, 0.15, 0.9)
if "mark seven" in mats:
    metal(mats["mark seven"], GOLD, 0.15, 1.5)
for m in [m for m in mats if m.name.startswith("string ")]:   # (a guitar's seven, a bass's five)
    b = m.node_tree.nodes.get("Principled BSDF")
    if b:
        setin(b, ("Emission Strength",), 1.4)
for o in bpy.data.objects:
    if o.type == "LIGHT":
        o.data.energy *= 1.6
key = light("poster key", "AREA", (0.9, -0.2, 0.7), (math.radians(20), math.radians(55), 0), 140.0, GOLD, size=0.5)
key.visible_diffuse = False   # a glint on the metal and lacquer, not a wash over everything
light("poster fill", "AREA", (0.9, -0.2, 0.7), (math.radians(20), math.radians(55), 0), 6.0, GOLD, size=0.8)
light("poster rim", "AREA", (-0.5, 0.5, 0.25), (math.radians(-60), math.radians(-40), 0), 30.0, RIMC, size=1.2)
world.node_tree.nodes["Background"].inputs["Color"].default_value = SKY
world.node_tree.nodes["Background"].inputs["Strength"].default_value = 0.03
mats["softbox"].node_tree.nodes["Emission"].inputs["Strength"].default_value = 0.5
for name, rough, spec in (("ebony", 0.75, 0.08), ("neck", 0.55, 0.12)):   # the neck matte, so the frets read
    b = mats[name].node_tree.nodes["Principled BSDF"]
    b.inputs["Roughness"].default_value = rough
    setin(b, ("Specular IOR Level", "Specular"), spec)
    setin(b, ("Coat Weight", "Clearcoat"), 0.0)
receivers = bpy.data.collections.new("comic receivers")
for o in bpy.data.objects:
    if o.type in ("MESH", "CURVE", "FONT") and not (o.active_material and o.active_material.name == "grid floor"):
        receivers.objects.link(o)
for o in bpy.data.objects:
    if o.type == "LIGHT":
        o.light_linking.receiver_collection = receivers
