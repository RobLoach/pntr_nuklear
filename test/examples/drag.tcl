# Drags a window by its title bar, from x y to toX toY, and checks that it moved there.
lassign $argv x y toX toY
frame 2
set title [pixel $x $y]
assert {[pixel $toX $toY] ne $title}
drag $x $y $toX $toY
assert pixel $toX $toY $title
