# Opens every section of the overview, from the bottom up, and scrolls through them.
frame 2
foreach y {204 184 164 144 124 104} {
    click 100 $y
    frame
}
for {set i 0} {$i < 40} {incr i} {
    wheel -1
    frame
}
key a
click 100 300
