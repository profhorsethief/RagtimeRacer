
#
# Procedure to get course name, author, and par time from course.tcl file.
#
proc get_course_info { } {
    if [catch {open course.tcl r} fileId] {
	puts stderr "Couldn't open course.tcl in [pwd]"
	return {}
    }

    set name ""
    set author ""
    set par_time ""

    while {[gets $fileId line] >= 0} {
	regexp {tux_course_name *([^;]*)} $line match name
	regexp {tux_course_author *([^;]*)} $line match author
	regexp {tux_par_time *([^;]*)} $line match par_time

	if { $author != "" && $name != "" && $par_time != "" } {
	    break;
	}
    }

    if { $author == "" } {
	set author "Unknown"
    }

    if { $name == "" } {
	set name "Unknown"
    }

    if { $par_time == "" } {
        set par_time 120.0
    } 

    # Remove quotes around strings, etc.; e.g. "Jasmin Patry" -> Jasmin Patry
    eval "set name $name"
    eval "set author $author"
    eval "set par_time $par_time"

    return [list $name $author $par_time];
}

set cwd [pwd]
tux_goto_data_dir

tux_load_texture noicon textures/noicon.png

tux_load_texture no_preview courses/textures/hud/nopreview.png
tux_bind_texture no_preview no_preview

tux_open_courses [concat \
    { \
    { \
        -course bunny_hill -name "Learning Zone" \
            -description "Learn to steer on gentle slopes. Gather as many missing songbook pages as you can!" \
                    -par_time 40.0 \
                    -conditions sunny -no_speed \
    } \
    { \
        -course frozen_river -name "Blackcomb Glacier" \
            -description "Find your way across the icy slope and recover the scattered pages." \
                    -par_time 80.0 \
                    -conditions sunny \
    } \
    { \
        -course twisty_slope -name "Harmony Ridge" \
            -description "Tight turns make collecting pages tricky. Steer carefully and keep your rhythm." \
                    -par_time 40.0  -no_speed \
    } \
    { \
        -course bumpy_ride -name "Harmony Horseshoes" \
            -description "Line up before the ramps, then sail over the snow to find the missing music." \
                    -par_time 40.0 \
                    -conditions sunny -no_speed \
    } \
    { \
        -course penguins_cant_fly -name "7th Heaven" \
            -description "Build speed and stay in control to gather pages from the snowy mountainside." \
                    -par_time 120.0 \
    } \
    { \
        -course slippy_slidey -name "Peak to Creek" \
            -description "Choose your route down the mountain and collect the scattered sheet music." \
                    -par_time 120.0 \
                    -conditions sunny \
    } \
    { \
        -course chinese_wall -name "The Saddle" \
            -description "Find a path down the steep slope and recover the missing pages." \
                    -par_time 120.0 \
                    -conditions sunny \
    } \
    { \
        -course bobsled_ride -name "The Whistler Slide" \
            -description "Follow the twisting icy course and try to retrieve the songbook pages." \
                    -par_time 80.0 -conditions sunny \
    } \
    { \
        -course ski_jump -name "Crescendo" \
            -description "Aim for airtime and perform tricks while gathering pages from the snow." \
                    -par_time 40.0 \
                    -conditions evening -no_speed \
    } \
    { \
        -course half_pipe -name "Blackcomb Terrain" \
            -description "Perform tricks for a higher score, gather pages and watch the clock." \
                    -par_time 80.0 \
                    -conditions sunny -no_speed \
    } \
    { \
        -course off_piste_skiing -name "Flute Bowl" \
            -description "Explore the slope, avoid trees, and use jumps to reach the scattered pages." \
                    -par_time 120.0 \
                    -conditions evening \
    } \
    { \
        -course in_search_of_vodka -name "Symphony Bowl" \
            -description "Search the snowy mountain after dark for the last scattered pages of the songbook." \
                    -par_time 120.0 \
                    -conditions night \
    } \
    } \
]

#cd courses

tux_load_texture herring_run_icon courses/textures/hud/herringrunicon.png 0
tux_load_texture cup_icon courses/textures/hud/cupicon.png 0

tux_events {
    {
        -name "Tutorials" -icon herring_run_icon -cups {
            {
                -name "Tutorials" -icon cup_icon -races {
                    {
                        -course bunny_hill \
                                -name "Basic tutorial" \
                                -description "Learn here the basics commands needed to play the game." \
                                -herring { 0 0 0 0 } \
                                -time { 37 37 37 37 } \
                                -score { 0 0 0 0 } \
                                -mirrored no -conditions sunny \
                                -windy no -snowing no
                    }
                    {
                       -course frozen_river \
                                -name "Jump tutorial" \
                                -description "Learn here all the things you can do in the air to get better !" \
                                -herring { 0 0 0 0 } \
                                -time { 42 42 42 42 } \
                                -score { 0 0 0 0 } \
                                -mirrored no -conditions sunny \
                                -windy no -snowing no
                    }
                }
             }            
        
			
		}
	}	
}


