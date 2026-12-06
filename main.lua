package.cpath = "./?.so;" .. package.cpath

local modules = require("modules")

local knowledge = modules.GoodMap()

print(knowledge)

local knowledge_patterns, knowlegde_tokens = modules.parse()
print(knowledge_patterns[1])
print(knowledge_tokens)

local function LoadBar(amount, length)
	length = length or 50
	return coroutine.wrap(function()
		local bar_point = length / amount
		local bar = 0
		while amount > 0 do
			amount = amount - 1
			bar = bar + bar_point
			io.write(
				string.rep("\b", length+15) ..
				string.rep("█", math.floor(bar)) ..
				string.rep(" ", length-math.floor(bar)) ..
				string.format(" %6.2f%%", bar/length*100)
			)
			io.flush()
			coroutine.yield(nil)
		end
	end)
end

local bar = LoadBar(100, 100)
for _ = 1, 100 do
	bar()
end
print()
