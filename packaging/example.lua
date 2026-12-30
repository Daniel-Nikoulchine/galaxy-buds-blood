-- Start with ./buds --script packaging/example.lua --demo
function on_status(s)
    if not s.model then return end
    print(s.model, s.left, s.right, s.noise)
    if s.simulated and s.noise == "anc" then command("ambient") end
end

function on_packet(direction, id, payload)
    print(direction, id, #payload)
end
