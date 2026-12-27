-- A mod's own scene in the place of the duel's field. scene.glb is made by make_scene.py beside it; one exported by Blender
-- (File > Export > glTF 2.0, format "glTF Binary") goes the same way.
local scene

function frame()
    if yfm.model.field() then
        scene = scene or assert(yfm.model.load("scene.glb"))
        yfm.model.draw(scene, {
            sky = { 0x3878C8, 0xB8D8E8 }, -- above, and at the horizon
            over = yfm.setting("over"),
            yaw = yfm.setting("turn"),
        })
    end
end
