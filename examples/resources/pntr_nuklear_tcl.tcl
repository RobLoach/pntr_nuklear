# Draws a shape, with a window to change it. The widgets keep their values in these variables.
set shape circle
set color Gold
set size 80
set outline 0
set message "Hello from Tcl!"
set clicks 0

# Runs every frame.
proc update {} {
    global shape color size outline message clicks

    # pntr_tcl draws on the screen
    clear #141414
    if {$shape eq "circle"} {
        fillcircle 440 220 $size $color
        if {$outline} { circle 440 220 $size white 4 }
    } else {
        set x [expr {440 - $size}]
        set y [expr {220 - $size}]
        set width [expr {$size * 2}]
        fillrect $x $y $width $width $color
        if {$outline} { rect $x $y $width $width white 4 }
    }
    text 440 380 white $message -align center

    # pntr_nuklear_tcl draws on top of it
    nk window "Shape" 20 20 240 330 {border movable scalable minimizable title} {
        nk row 30 2
        nk option "Circle" shape circle
        nk option "Square" shape square

        nk row 30 {60 *}
        nk label "Color"
        nk combo color {Gold SkyBlue Lime Pink}
        nk label "Size"
        nk slider size 10 120
        nk label "Text"
        nk edit message

        nk row 30
        nk checkbox "Outline" outline

        nk tooltip "Go on, click it"
        if {[nk button "Clicked $clicks times"]} { incr clicks }

        nk tree "More" {
            nk row 30
            nk property "Exact size" size 10 120
        }
    }
}
