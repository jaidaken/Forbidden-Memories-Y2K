-- A monster of the disc stands in the middle of the duel's field and turns slowly; when the player's side hurts the opponent it
-- plays its attack. What it is doing is in yfm.state, so a save state brings it back in the middle of a blow.
local model = yfm.model
yfm.state = { yaw = 0 } -- and monster, its number, once it is loaded, with the card it is of

function frame()
    local state, card = yfm.state, yfm.setting("card")
    if not model.field() then return end -- no duel, or another screen of it
    if state.monster and state.card ~= card then
        model.free(state.monster)
        state.monster = nil
    end
    if state.card ~= card then
        local why
        state.card = card -- asked once: a card without a model is not asked for again each frame
        state.monster, why = model.load(card)
        if not state.monster then yfm.log("card %d: %s", card, why) end
    end
    if not state.monster then return end
    state.yaw = (state.yaw + 8) % 4096 -- 4096 is a whole turn
    model.draw(state.monster, { stand = true, x = 0, y = 0, z = 0, yaw = state.yaw, scale = yfm.setting("size") })
end

yfm.after("damage", function(e)
    if yfm.state.monster and e.side == 1 and e.amount > 0 then model.play(yfm.state.monster, "attack", 100, true) end
end)
