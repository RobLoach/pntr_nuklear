# Each check builds a window that fills the screen, usually with rows 30 pixels tall, 4 apart.
proc build {body} {
    proc gui {} "uplevel #0 {nk window Test 0 0 300 200 noscrollbar {
        $body
    }}"
    frame 2
}

# Click in a row, starting from 0, then move the mouse out of the way.
proc clickrow {row {x 150}} {
    click $x [expr {19 + $row * 34}]
    mouse 299 199
    frame
}

# The error of a script, or "none".
proc fails {script} {
    if {[catch {uplevel #0 $script} message]} { return $message }
    return none
}

proc check {actual expected} {
    assert {$actual eq $expected} "expected \"$expected\" but got \"$actual\""
}

# Buttons
set clicks 0
set result ""
build { nk row 30; if {[nk button "Click"]} { incr clicks }; nk row 30 2; nk button "Left"; if {[nk button "Right"]} { set result right } }
check $clicks 0
clickrow 0
check $clicks 1
clickrow 1 50
check $result ""
clickrow 1 250
check $result right

# Widths of columns
build { nk row 30 {50 * 50}; nk button "A"; if {[nk button "B"]} { set result middle }; nk button "C"; nk row 30 2 40; nk button "D"; if {[nk button "E"]} { set result static } }
clickrow 0 220
check $result middle
clickrow 1 60
check $result static

# Checkboxes and options, which create their variables
set changes 0
build { nk row 30; incr changes [nk checkbox "Check" checked]; incr changes [nk option "Easy" mode easy]; incr changes [nk option "Hard" mode hard] }
check "$checked:$mode:$changes" 0::0
clickrow 0 15
check "$checked:$mode:$changes" 1::1
clickrow 2 15
check "$checked:$mode:$changes" 1:hard:2
clickrow 2 15
check "$checked:$mode:$changes" 1:hard:2
clickrow 1 15
set checked no
frame
check "$checked:$mode:$changes" no:easy:3

# Sliders and properties, with whole numbers or not
set changes 0
build { nk row 30; incr changes [nk slider whole 0 10]; incr changes [nk slider part 0 1 0.25]; incr changes [nk property "#Size" size 5 50 5]; nk slider kept 0 1.0 }
check "$whole:$size:$changes" 0:5:0
assert {$part == 0}
drag 12 19 298 19 5
drag 10 53 160 53 1
clickrow 2 285
check "$whole:$size" 10:10
assert {$part == 0.5}
assert {$changes > 2}
set whole 99
set size 7.9
set part -3
frame
check $whole:$size 10:7
assert {$part == 0}

# Progress bars
set done 30
build { nk row 30; nk progress done 100; nk progress created 5 }
check $done:$created 30:0
assert {[pixel 40 19] ne [pixel 200 19]}

# Typing, up to PNTR_NUKLEAR_TCL_EDIT_SIZE unless a script set more
set entered 0
build { nk row 30; if {[nk edit name]} { incr entered } }
check $name ""
clickrow 0
type "Hello"
check $name:$entered Hello:0
key backspace
check $name Hell
key enter
check $name:$entered Hell:1
clickrow 0
type "123456"
check $name Hell123
key enter
set name "A long line of text"
frame
check $name "A long line of text"

# Combos
set changes 0
build { nk row 30; incr changes [nk combo pick {One "Number Two" Three}] }
check $pick:$changes One:0
clickrow 0
click 50 56
frame
check $pick:$changes "Number Two:1"
set pick Four
frame
check $pick:$changes One:1

# Groups and trees
set clicks 0
build { nk row 80; nk group Group {border title} { nk button A }; nk tree Tree { nk row 30; if {[nk button "Inside"]} { incr clicks } }; nk tree Open 1 { nk label "Open" } }
set closed [ascii 60]
click 15 100
mouse 299 199
frame 2
assert {[ascii 60] ne $closed}
click 150 130
check $clicks 1

# Labels, spacing and tooltips
build { nk row 30; nk label A; nk label B center; nk label C right; nk row 0 2; nk spacing; nk tooltip "Tip"; nk label "Wrapped text" wrap }
set before [ascii 60]
mouse 200 115
frame 2
assert {[ascii 60] ne $before}
mouse 299 199

# Closing a window, then opening it again
set open 1
proc gui {} { if {$::open} { set ::open [nk window Closable 0 0 300 200 {title closable} { nk label Hi }] } }
frame 2
check $open 1
click 287 14
frame 2
check $open 0
set open 1
frame 2
check $open 1

# Errors, and what a body returns, still end the window, group and tree, so that the next frame works
set message ""
proc gui {} {
    catch { nk window Test 0 0 300 200 { nk group G { nk tree T 1 { nope } } } } ::message
    foreach i {1 2} { nk window Loop 0 0 9 9 { break } }
    nk window Loop2 0 0 9 9 { nk row 20 }
}
frame 3
check $message {invalid command name "nope"}

foreach {script expected} {
    {nk} {wrong # args: should be "nk command ?arg ...?"}
    {nk nope} {unknown command "nk nope"}
    {nk button A} {nk button must be in a window}
    {nk button} {wrong # args: should be "nk button text"}
    {nk window W 0 0 -1 9 {}} {expected a number from 0 to 1000000 but got "-1"}
    {nk window W 0 0 9 9 {title nope} {}} {unknown flag "nope"}
    {nk window W 0 0 9 9 { nk window X 0 0 9 9 {} }} {a window can't be inside of another}
    {nk window X 0 0 9 9 {}; nk window X 0 0 9 9 {}} {there's already a window "X" in this frame}
} {
    check [fails $script] $expected
    proc gui {} {}
    frame
}

set text words
foreach {script expected} {
    {nk row 30 0} {a row needs at least 1 column}
    {nk row 30 {1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17}} {a row can't have more than 16 widths}
    {nk label A up} {unknown alignment "up", use left, center, right or wrap}
    {nk slider v 5 5} {the max must be more than the min}
    {nk slider v 0 5 0} {the step must be more than 0}
    {nk slider text 0 5} {expected floating-point number but got "words"}
    {nk checkbox A text} {expected boolean value but got "words"}
    {nk progress v 0} {the max must be more than 0}
    {nk combo v {}} {a combo needs at least 1 item}
    {nk spacing 0} {the columns must be from 1 to 1000}
} {
    build "nk row 30; set result \[fails {$script}\]"
    check $result $expected
}
