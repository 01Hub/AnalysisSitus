############################################################################
# This file defines scripts for execution of TCL tests.
# It should be loaded automatically when testing is started, and provides
# top-level commands starting with 'test'.
# Type 'help test' to get their synopsis.
#
# Note: procedures with names starting with underscore are for internal use
#       inside the test system.
############################################################################

# Default verbose level for command _run_test.
set _tests_verbose 0

set _dlog_add_info    "info"
set _dlog_add_error   "error"
set _dlog_add_notice  "notice"
set _dlog_add_warning "warning"

# Regexp for parsing test case results in summary log.
set _test_case_regexp {^CASE\s+([\w.-]+)\s+([\w.-]+)\s+([\w.-]+)\s*:\s*([\w]+)(.*)}

# Basic command to run indicated test case.
help test {
  Run specified test case.

  Use: test group grid casename [options...]

  Allowed options are:

  -outfile filename: set log file (should be non-existing),
                     it is possible to save log file in text file or
                     in html file(with snapshot), for that "filename"
                     should have ".html" extension.

  -overwrite: force writing log in existing file.

  -errors: show all lines from the log report that are recognized as errors.
}
proc test {group grid casename {args {}}} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    # set default values of arguments
    set errors 0
    set logfile ""
    set overwrite 0

    # get test case paths (will raise error if input is invalid)
    _get_test $group $grid $casename dir gridname casefile

    # check arguments
    for {set narg 0} {$narg < [llength $args]} {incr narg} {
        set arg [lindex $args $narg]

        # output log file
        if { $arg == "-outfile" } {
            incr narg
            if { $narg < [llength $args] && ! [regexp {^-} [lindex $args $narg]] } {
                set logfile [lindex $args $narg]
            } else {
                error "Option -outfile requires argument"
            }
            continue
        }

        # allow overwrite existing log
        if { $arg == "-overwrite" } {
            set overwrite 1
            continue
        }

        # if errors specified as "-errors", convert it to bool
        if { $arg == "-errors" } {
            set errors t
            continue
        }

        # unsupported option
        error "Error: unsupported option \"$arg\""
    }

    if { $logfile != "" } {
        uplevel set imagedir "[file dirname $logfile]"
        uplevel set test_image "[file rootname [file tail $logfile]]"
    }

    # run test
    uplevel _run_test $dir $group $gridname $casefile script_text

    # Save script's text.
    if {$logfile != ""} {
        set script_fd [open "[file rootname $logfile].script" w]
        fconfigure $script_fd -translation lf
        foreach line ${::script_text} { puts $script_fd $line }
        close $script_fd
    }

    # check log
    _check_log $dir $group $gridname $casename $errors [dlog get] summary html_log

    # create log file
    if { ! $overwrite && [file isfile $logfile] } {
        error "Error: Specified log file \"$logfile\" exists; please remove it before running test or use -overwrite option"
    }

    if {$logfile != ""} {
        if {[file extension $logfile] == ".html"} {
            if {[regexp {vdump -filename ([^\s\n]+)} $html_log dump snapshot]} {
                catch {file copy -force $snapshot [file rootname $logfile][file extension $snapshot]}
            }

            # create styles css file.
            _generate_style_css "[file dirname $logfile]/styles.css"

            _log_html $logfile $html_log "./styles.css" "test $group $grid $casename"

            # remove intermediate script file generated during run test
            if { [file exists "[file rootname $logfile].script"] } {
                file delete "[file rootname $logfile].script"
            }
        } else {
            _log_save $logfile "[dlog get]\n$summary" "test $group $grid $casename"
        }

        dlog add info "Detailed log is saved in <a style='color:rgb(200, 230, 70); font-weight:bold;' href=\"$logfile\">$logfile</a>"
    }

    return
}

# Basic command to run indicated test case.
help testgrid {
  Run all tests, or specified group, or one grid.

  Use: testgrid [groupmask [gridmask [casemask]]] [options...]

  Allowed options are:

  -exclude N: exclude group, subgroup or single test case from executing, where
              N is name of group, subgroup or case. Excluded items should be separated by comma.
              Option should be used as the first argument after list of executed groups, grids, and test cases.

  -parallel N: run N parallel processes (default is number of CPUs, 0 to disable)

  -nodetach: in this mode the test case's code will be executed in caller thread without creation of separate detached asiExe.exe process

  -refresh N: save summary logs every N seconds (default 15, minimal 1, 0 to disable)

  -outdir dirname: set log directory (should be empty or non-existing)

  -overwrite: force writing logs in existing non-empty directory

  -xml filename: write XML report for Jenkins (in JUnit-like format)

  -regress dirname: re-run only a set of tests that have been detected as regressions on some previous run.

  -skipped dirname: re-run only a set of tests that have been skipped on some previous run.
                    Here "dirname" is path to directory containing results of previous run.

  -skip N: skip first N tests (useful to restart after abort)

  -cleanup: clean the 'outdir' forcibly.

  Groups, grids, and test cases to be executed can be specified by list of file
  masks, separated by spaces or comma; default is all (*).
}
proc testgrid {args} {
    global env tcl_platform _tests_verbose
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    ######################################################
    # check arguments
    ######################################################

    # check that environment variable defining paths to test scripts is defined
    if { ! [info exists env(ASI_TEST_CASES)] || 
        [llength $env(ASI_TEST_CASES)] <= 0 } {
        error "Error: Environment variable ASI_TEST_CASES is not defined"
    }

    # treat options
    set parallel [_get_nb_cpus]
    set nodetach 0
    set refresh 15
    set logdir ""
    set overwrite 0
    set xmlfile ""
    set exc_group 0
    set exc_grid 0
    set exc_case 0
    set regress 0
    set skipped 0
    set logdir_regr ""
    set logdir_skip ""
    set nbskip 0
    set cleanup 0
    for {set narg 0} {$narg < [llength $args]} {incr narg} {
        set arg [lindex $args $narg]

        # parallel execution
        if { $arg == "-parallel" } {
            incr narg
            if { $narg < [llength $args] && ! [regexp {^-} [lindex $args $narg]] } { 
                set parallel [expr [lindex $args $narg]]
            } else {
                error "Option -parallel requires argument"
            }
            continue
        }

        # refresh logs time
        if { $arg == "-refresh" } {
            incr narg
            if { $narg < [llength $args] && ! [regexp {^-} [lindex $args $narg]] } { 
                set refresh [expr [lindex $args $narg]]
            } else {
                error "Option -refresh requires argument"
            }
            continue
        }

        # nodetach mode
        if { $arg == "-nodetach" } {
            set nodetach 1
            continue
        }

        # output directory
        if { $arg == "-outdir" } {
            incr narg
            if { $narg < [llength $args] && ! [regexp {^-} [lindex $args $narg]] } { 
                set logdir [lindex $args $narg]
            } else {
                error "Option -outdir requires argument"
            }
            continue
        }

        # allow overwrite logs
        if { $arg == "-overwrite" } {
            set overwrite 1
            continue
        }

        # clean up directory forcibly
        if { $arg == "-cleanup" } {
            set cleanup 1
            continue
        }

        # refresh logs time
        if { $arg == "-xml" } {
            incr narg
            if { $narg < [llength $args] && ! [regexp {^-} [lindex $args $narg]] } { 
                set xmlfile [lindex $args $narg]
            }
            if { $xmlfile == "" } {
                set xmlfile TESTS-summary.xml
            }
            continue
        }

        # re-run only a set of tests that have been detected as regressions on some previous run
        if { $arg == "-regress" || $arg == "-skipped" } {
            incr narg
            if { $narg < [llength $args] && ! [regexp {^-} [lindex $args $narg]] } {
                if { $arg == "-regress" } {
                    set logdir_regr [file normalize [string trim [lindex $args $narg]]]
                    set regress 1
                } else {
                    set logdir_skip [file normalize [string trim [lindex $args $narg]]]
                    set skipped 1
                }
            } else {
                error "Option $arg requires argument"
            }
            continue
        }

        # skip N first tests
        if { $arg == "-skip" } {
            incr narg
            if { $narg < [llength $args] && [string is integer [lindex $args $narg]] } { 
                set nbskip [lindex $args $narg]
            } else {
                error "Option -skip requires integer argument"
            }
            continue
        }

        # exclude group, subgroup or single test case from executing
        if { $arg == "-exclude" } {
            incr narg
            if { $narg < [llength $args] && ! [regexp {^-} [lindex $args $narg]] } {
                set argts $args
                set idx_begin [string first " -ex" $argts]
                if { ${idx_begin} != "-1" } {
                    set argts [string replace $argts 0 $idx_begin]
                }
                set idx_exclude [string first "exclude" $argts]
                if { ${idx_exclude} != "-1" } {
                    set argts [string replace $argts 0 $idx_exclude+7]
                }
                set idx [string first " -" $argts]
                if { ${idx} != "-1" } {
                    set argts [string replace $argts $idx end]
                }
                set argts [split $argts ,]
                foreach argt $argts {
                    if { [llength $argt] == 1 } {
                        lappend exclude_group $argt
                        set exc_group 1
                    } elseif { [llength $argt] == 2 } {
                        lappend exclude_grid $argt
                        set exc_grid 1
                        incr narg
                    } elseif { [llength $argt] == 3 } {
                        lappend exclude_case $argt
                        set exc_case 1
                        incr narg
                        incr narg
                    }
                }
            } else {
                error "Option -exclude requires argument"
            }
            continue
        }

        # unsupported option
        if { [regexp {^-} $arg] } {
            error "Error: unsupported option \"$arg\""
        }

        # treat arguments not recognized as options as group and grid names
        if { ! [info exists groupmask] } {
            set groupmask [split $arg ,]
        } elseif { ! [info exists gridmask] } {
            set gridmask [split $arg ,]
        } elseif { ! [info exists casemask] } {
            set casemask [split $arg ,]
        } else {
            error "Error: cannot interpret argument $narg ($arg)"
        }
    }

    if { $nodetach && $parallel > 0 } {
        dlog add warning "Option 'parallel (N = $parallel)' will be set to 0 forcibly due to active 'nodetach' mode."

        set parallel 0
    }

    # check that target log directory is empty or does not exist
    set logdir [file normalize [string trim $logdir]]
    if { $logdir == "" } {
        # if specified logdir is empty string, generate unique name like 
        # results/<branch>_<timestamp>
        set prefix ""
        if { ! [catch {exec git branch} gitout] &&
             [regexp {[*] ([\w-]+)} $gitout res branch] } {
            set prefix "${branch}_"
        }
        set logdir "results/${prefix}[clock_format %Y-%m-%dT%H%M]"

        set logdir [file normalize $logdir]
    }

    if { [file isdirectory $logdir] && $cleanup && [catch {file delete -force $logdir}] } {
        error "Error: Cannot remove specified log directory \"$logdir\" forcibly"
    }

    if { [file isdirectory $logdir] && ! $overwrite && ! [catch {glob -directory $logdir *}] } {
        error "Error: Specified log directory \"$logdir\" is not empty; please clean it before running tests"
    }

    if { [catch {file mkdir $logdir}] || ! [file writable $logdir] } {
        error "Error: Cannot create directory \"$logdir\", or it is not writable"
    }

    # masks for search of test groups, grids, and cases
    if { ! [info exists groupmask] } { set groupmask * }
    if { ! [info exists gridmask ] } { set gridmask  * }
    if { ! [info exists casemask ] } { set casemask  * }

    # Find test cases with FAILED and IMPROVEMENT statuses in previous run
    # if option "regress" is given
    set rerun_group_grid_case {}

    if { ${regress} > 0 || ${skipped} > 0 } {
        if { "${groupmask}" != "*"} {
            lappend rerun_group_grid_case [list $groupmask $gridmask $casemask]
        }
    } else {
        lappend rerun_group_grid_case [list $groupmask $gridmask $casemask]
    }

    if { ${regress} > 0 } {
        if { [file exists ${logdir_regr}/tests.log] } {
            set fd [open ${logdir_regr}/tests.log]
            while { [gets $fd line] >= 0 } {
                if {[regexp {CASE ([^\s]+) ([^\s]+) ([^\s]+): FAILED}      $line dump group grid casename] ||
                    [regexp {CASE ([^\s]+) ([^\s]+) ([^\s]+): IMPROVEMENT} $line dump group grid casename]} {
                    lappend rerun_group_grid_case [list $group $grid $casename]
                }
            }
            close $fd
        } else {
            error "Error: file ${logdir_regr}/tests.log is not found, check your input arguments!"
        }
    }
    if { ${skipped} > 0 } {
        if { [file exists ${logdir_skip}/tests.log] } {
            set fd [open ${logdir_skip}/tests.log]
            while { [gets $fd line] >= 0 } {
                if {[regexp {CASE ([^\s]+) ([^\s]+) ([^\s]+): SKIPPED} $line dump group grid casename] } {
                    lappend rerun_group_grid_case [list $group $grid $casename]
                }
            }
            close $fd
        } else {
            error "Error: file ${logdir_skip}/tests.log is not found, check your input arguments!"
        }
    }

    ######################################################
    # prepare list of tests to be performed
    ######################################################

    # list of tests, each defined by a list of:
    # test scripts directory
    # group (subfolder) name
    # grid (subfolder) name
    # test case name
    # path to test case file
    set tests_list {}

    foreach group_grid_case ${rerun_group_grid_case} {

        set groupmask [lindex $group_grid_case 0]
        set gridmask  [lindex $group_grid_case 1]
        set casemask  [lindex $group_grid_case 2]

        # iterate by all script paths
        foreach dir [lsort -unique [_split_path $env(ASI_TEST_CASES)]] {
            # protection against empty paths
            set dir [string trim $dir]
            if { $dir == "" } { continue }

            if { $_tests_verbose > 0 } { _log_and_puts log "Examining tests directory $dir" $_dlog_add_info }

            # check that directory exists
            if { ! [file isdirectory $dir] } {
                _log_and_puts log "Warning: directory $dir listed in ASI_TEST_CASES does not exist, skipped" $_dlog_add_warning
                continue
            }

            # search all directories in the current dir with specified mask
            if [catch {glob -directory $dir -tail -types d {*}$groupmask} groups] { continue }

            # exclude selected groups from all groups
            if { ${exc_group} > 0 } {
                foreach exclude_group_element ${exclude_group} {
                    set idx [lsearch $groups "${exclude_group_element}"]
                    if { ${idx} != "-1" } {
                        set groups [lreplace $groups $idx $idx]
                    } else {
                        continue
                    }
                }
            }

            # iterate by groups
            if { $_tests_verbose > 0 } { _log_and_puts log "Groups to be executed: $groups" $_dlog_add_info }
            foreach group [lsort -dictionary $groups] {
                if { $_tests_verbose > 0 } { _log_and_puts log "Examining group directory $group" $_dlog_add_info }

                # file grids.list must exist: it defines sequence of grids in the group
                if { ! [file exists $dir/$group/grids.list] } {
                    _log_and_puts log "Warning: directory $dir/$group does not contain file grids.list, skipped" $_dlog_add_warning
                    continue
                }

                # read grids.list file and make a list of grids to be executed
                set gridlist {}
                set fd [open $dir/$group/grids.list]
                set nline 0
                while { [gets $fd line] >= 0 } {
                    incr nline

                    # skip comments and empty lines
                    if { [regexp "\[ \t\]*\\#.*" $line] } { continue }
                    if { [string trim $line] == "" } { continue }

                    # get grid id and name
                    if { ! [regexp "^\(\[0-9\]+\)\[ \t\]*\(\[A-Za-z0-9_.-\]+\)\$" $line res gridid grid] } {
                        _log_and_puts log "Warning: cannot recognize line $nline in file $dir/$group/grids.list as \"gridid gridname\"; ignored" $_dlog_add_warning
                        continue
                    }

                    # check that grid fits into the specified mask
                    foreach mask $gridmask {
                        if { $mask == $gridid || [string match $mask $grid] } {
                            lappend gridlist $grid
                        }
                    }
                }
                close $fd

                # exclude selected grids from all grids
                if { ${exc_grid} > 0 } {
                    foreach exclude_grid_element ${exclude_grid} {
                        set exclude_elem [lindex $exclude_grid_element end]
                        set idx [lsearch $gridlist "${exclude_elem}"]
                        if { ${idx} != "-1" } {
                            set gridlist [lreplace $gridlist $idx $idx]
                        } else {
                            continue
                        }
                    }
                }

                # iterate by all grids
                foreach grid $gridlist {

                    # check if this grid is aliased to another one
                    set griddir $dir/$group/$grid
                    if { [file exists $griddir/cases.list] } {
                        set fd [open $griddir/cases.list]
                        if { [gets $fd line] >= 0 } {
                            set griddir [file normalize $dir/$group/$grid/[string trim $line]]
                        }
                        close $fd
                    }

                    # check if grid directory actually exists
                    if { ! [file isdirectory $griddir] } {
                        _log_and_puts log "Error: tests directory for grid $grid ($griddir) is missing; skipped" $_dlog_add_error
                        continue
                    }

                    # create directory for logging test results
                    if { $logdir != "" } { file mkdir $logdir/$group/$grid }

                    # iterate by all tests in the grid directory
                    if { [catch {glob -directory $griddir -type f {*}$casemask} testfiles] } { continue }

                    # exclude selected test cases from all testfiles
                    if { ${exc_case} > 0 } {
                        foreach exclude_case_element ${exclude_case} {
                            set exclude_casegroup_elem [lindex $exclude_case_element end-2]
                            set exclude_casegrid_elem [lindex $exclude_case_element end-1]
                            set exclude_elem [lindex $exclude_case_element end]
                            if { ${exclude_casegrid_elem} == "${grid}" } {
                                set idx [lsearch $testfiles "${dir}/${exclude_casegroup_elem}/${exclude_casegrid_elem}/${exclude_elem}"]
                                if { ${idx} != "-1" } {
                                    set testfiles [lreplace $testfiles $idx $idx]
                                } else {
                                    continue
                                }
                            }
                        }
                    }

                    foreach casefile [lsort -dictionary $testfiles] {
                        # filter out files with reserved names
                        set casename [file tail $casefile]
                        if { $casename == "begin" || $casename == "end" ||
                             $casename == "parse.rules" } {
                            continue
                        }

                        if { $nbskip > 0 } {
                            incr nbskip -1
                        } else {
                            # Check if current test matches exclude pattern
                            set should_exclude 0
                            if { ${exc_case} > 0 } {
                              foreach excl $exclude_case {
                                  if {[string match "$group" [lindex $excl 0]] && 
                                      [string match "$grid" [lindex $excl 1]] && 
                                      [string match "$casename" [lindex $excl 2]]} {
                                      set should_exclude 1
                                      break
                                  }
                              }
                            }
                            if {!$should_exclude} {
                                lappend tests_list [list $dir $group $grid $casename $casefile]
                            }
                        }
                    }
                }
            }
        }
    }
    set nb_tests [llength $tests_list]
    if { $nb_tests < 1 } {
        error "Error: no tests are found, check your input arguments and variable ASI_TEST_CASES!"
    } else {
        dlog add info "Running tests (total $nb_tests test cases)..."
    }
    ######################################################
    # run tests
    ######################################################
    
    # log command arguments and environment
    lappend log "Command: testgrid $args"
    lappend log "Host: [info hostname]"
    lappend log "Started on: [clock_format '%Y-%m-%d %H:%M:%S']"
    #catch {lappend log "DRAW build:\n[dversion]" }
    #catch { pload VISUALIZATION; vinit g/v/info -virtual -w 2 -h 2 }
    #catch { lappend log "[vglinfo -complete -lineWidth 80]" }
    #catch { vclose g/v/info 0 }

    lappend log "\n<details>"
    lappend log "    <summary>Environment variables</summary>"
    foreach envar [lsort [array names env]] {
        lappend log "$envar=\"$env($envar)\""
    }
    lappend log "</details>"

    set refresh_timer [clock_seconds]

    uplevel dchrono _timer_testgrid reset
    uplevel dchrono _timer_testgrid start

    # Force to create s single worker in case of non-parallel mode.
    set use_worker 1
    if { $parallel == 0 } {
        set parallel 1
    }

    # if parallel execution is requested, allocate thread pool
    if { $parallel > 0 } {
        if { ! [info exists tcl_platform(threaded)] || [catch {package require Thread}] } {
            _log_and_puts log "Warning: Tcl package Thread is not available, running in sequential mode" $_dlog_add_warning
            set parallel 0
        } else {
            set worker [tpool::create -minworkers $parallel -maxworkers $parallel]
            # suspend the pool until all jobs are posted, to prevent blocking of the process
            # of starting / processing jobs by running threads
            catch {tpool::suspend $worker}
            if { $_tests_verbose > 0 } { _log_and_puts log "Executing tests in (up to) $parallel threads" $_dlog_add_info }
            # limit number of jobs in the queue by reasonable value
            # to prevent slowdown due to unnecessary queue processing
            set nbpooled 0
            set nbpooled_max [expr 10 * $parallel]
            set nbpooled_ok  [expr  5 * $parallel]
        }
    }

    # start test cases
    notifier-reset
    notifier-set-message-key "Going to test $nb_tests case(s)..."
    notifier-init $nb_tests

    if { $nodetach } {
        set use_worker 0

        fconfigure stdout -encoding utf-8
        fconfigure stdin -encoding utf-8
    }

    set userbreak 0
    set index 1
    foreach test_def $tests_list {

        # check for user break
        if { $userbreak || "[info commands dbreak]" == "dbreak" && [catch dbreak] } {
            set userbreak 1
            break
        #
        }

        # check for notifier.IsCancelling().
        if { $userbreak || "[notifier-is-cancelling]" } {
            set userbreak 1
            break
        #
        }

        set dir       [lindex $test_def 0]
        set group     [lindex $test_def 1]
        set grid      [lindex $test_def 2]
        set casename  [lindex $test_def 3]
        set casefile  [lindex $test_def 4]

        # command to set tests for generation of image in results directory
        set imgdir_cmd ""
        if { $logdir != "" } { set imgdir_cmd "set imagedir $logdir/$group/$grid" }

        # prepare command file for running test case in separate instance of DRAW
        set file_cmd "$logdir/$group/$grid/${casename}.tcl"
        # dlog add info "file_cmd = '${file_cmd}'"
        set fd_cmd [open $file_cmd w]

        # UTF-8 encoding is used by default on Linux everywhere, and "unicode" is set 
        # by default as encoding of stdin and stdout on Windows in interactive mode; 
        # however in batch mode on Windows default encoding is set to system one (e.g. 1252),
        # so we need to set UTF-8 encoding explicitly to have Unicode symbols transmitted 
        # correctly between calling and caller processes
        if { "$tcl_platform(platform)" == "windows" } {
            puts $fd_cmd "fconfigure stdout -encoding utf-8"
            puts $fd_cmd "fconfigure stdin -encoding utf-8"
        }

        # commands to set up and run test
        puts $fd_cmd "$imgdir_cmd"
        puts $fd_cmd "set test_image $casename"
        puts $fd_cmd "_run_test $dir $group $grid $casefile script_text"

        # Save executed script's text to the file.
        puts $fd_cmd "set script_fd \[open \"$logdir/$group/$grid/${casename}.script\" w\]"
        puts $fd_cmd "fconfigure \$script_fd -translation lf"
        puts $fd_cmd "foreach line \$script_text { puts \$script_fd \$line }"
        puts $fd_cmd "close \$script_fd"

        # use dlog command to obtain complete output of the test when it is absent (i.e. since OCCT 6.6.0)
        # note: this is not needed if echo is set to 1 in call to _run_test above
        # puts $fd_cmd "puts \[dlog get\]"

        # final 'exit' is needed when running on Linux under VirtualGl
        puts $fd_cmd "exit"
        close $fd_cmd

        # command to run DRAW with a command file;
        # note that empty string is passed as standard input to avoid possible 
        # hang-ups due to waiting for stdin of the launching process
        set command "exec <<{} asiExe.exe /runscript=$file_cmd"

        # run test case, either in parallel or sequentially
        if { $use_worker } {
            # parallel execution
            set job [tpool::post -nowait $worker "catch \"$command\" output; return \$output"]
            set job_def($job) [list $logdir $dir $group $grid $casename]
            incr nbpooled
            if { $nbpooled > $nbpooled_max } {
                _testgrid_process_jobs $worker $nbpooled_ok
            }
        } elseif { $nodetach } {
            notifier-set-message-key "\[$index/$nb_tests\] $group/$grid/${casename}"

            notifier-set-progress-off

            set ::imagedir $logdir/$group/$grid
            set ::test_image $casename
            uplevel _run_test $dir $group $grid $casefile script_text

            set script_fd [open "$logdir/$group/$grid/${casename}.script" w]
            fconfigure $script_fd -translation lf
            foreach line $::script_text { puts $script_fd $line }
            close $script_fd

            notifier-set-progress-on

            set output [dlog get]

            _log_test_case $output $logdir $dir $group $grid $casename log

            # update summary log with requested period
            if { $logdir != "" && $refresh > 0 && [expr [clock_seconds] - $refresh_timer > $refresh] } {
                # update and dump summary
                _log_summarize $logdir $log
                set refresh_timer [clock_seconds]
            }

            incr index

            notifier-step-progress 1
            notifier-process-events
        }
    }

    # get results of started threads
    if { $parallel > 0 } {
        _testgrid_process_jobs $worker
        # release thread pool
        if { $nbpooled > 0 } {
            tpool::cancel $worker [array names job_def]
        }
        catch {tpool::resume $worker}
        tpool::release $worker
    }

    notifier-set-progress-status "succeeded"

    uplevel dchrono _timer_testgrid stop
    uplevel dchrono _timer_testgrid show

    set time [lindex [split [uplevel dchrono _timer_testgrid show] "\n"] 0]

    if { $userbreak } {
        _log_and_puts log "*********** Stopped by user break ***********" $_dlog_add_error
        set time "${time} \nNote: the process is not finished, stopped by user break!"
    }

    ######################################################
    # output summary logs and exit
    ######################################################

    _log_summarize $logdir $log $time
    if { $logdir != "" } {
        dlog add info "Detailed logs are saved in <a style='color:rgb(200, 230, 70); font-weight:bold;' href=\"$logdir/summary.html\">$logdir/summary.html</a>"
    }
    if { $logdir != "" && $xmlfile != "" } {
        # XML output file is assumed relative to log dir unless it is absolute
        if { [ file pathtype $xmlfile] == "relative" } {
            set xmlfile [file normalize $logdir/$xmlfile]
        }
        _log_xml_summary $logdir $xmlfile $log 0
        dlog add info "XML summary is saved to $xmlfile"
    }

    return
}

# auxiliary: check all arguments
proc _check_args { args {options {}} {command_name ""}} {
  # check arguments
  for {set narg 0} {${narg} < [llength ${args}]} {incr narg} {
    set arg [lindex ${args} ${narg}]
    set toContinue 0
    foreach option ${options} {
      set option_name            [lindex ${option} 0]
      set variable_to_save_value [lindex ${option} 1]
      set get_value              [lindex ${option} 2]
      set local_value ""
      if { [_check_arg ${option_name} local_value ${get_value}] } {
        upvar 1 ${variable_to_save_value} ${variable_to_save_value}
        set ${variable_to_save_value} ${local_value}
        set toContinue 1
      }
    }
    if {${toContinue}} { continue }
    # unsupported option
    if { [regexp {^-} ${arg}] } {
      error "Error: unsupported option \"${arg}\""
    }
    error "Error: cannot interpret argument ${narg} (${arg})"
  }
  foreach option ${options} {
    set option_name            [lindex ${option} 0]
    set variable_to_save_value [lindex ${option} 1]
    set should_exist           [lindex ${option} 3]
    if {![info exists ${variable_to_save_value}] && ${should_exist} == 1} {
      error "Error: wrong using of command '${command_name}', '${option_name}' option is required"
    }
  }
}

help checkplatform {
  Return name of current platform if no options are given.

  Use: checkplatform [options...]

  Allowed options are:

    -windows : return 1 if current platform is 'Windows', overwise return 0
    -linux   : return 1 if current platform is 'Linux', overwise return 0
    -osx     : return 1 if current platform is 'MacOS X', overwise return 0

  Only one option can be used at once.
  If no option is given, procedure will return the name of current platform.
}
proc checkplatform {args} {
    set check_for_windows false
    set check_for_linux false
    set check_for_macosx false

    set options { {"-windows" check_for_windows 0}
                  {"-linux"   check_for_linux   0}
                  {"-osx"     check_for_macosx  0} }

    _check_args ${args} ${options} "checkplatform"

    if { [regexp "indows" $::tcl_platform(os)] } {
        set current_platform Windows
    } elseif { $::tcl_platform(os) == "Linux" } {
        set current_platform Linux
    } elseif { $::tcl_platform(os) == "Darwin" } {
        set current_platform MacOS
    }

    # no args are given
    if { !${check_for_windows} && !${check_for_linux} && !${check_for_macosx}} {
        return ${current_platform}
    }

    # check usage of proc checkplatform
    if { [expr [string is true ${check_for_windows}] + [string is true ${check_for_linux}] + [string is true ${check_for_macosx}] ] > 1} {
        error "Error: wrong usage of command checkplatform, only single option can be used at once"
    }

    # checking for Windows platform
    if { ${check_for_windows} && ${current_platform} == "Windows" } {
        return 1
    }

    # checking for Mac OS X platforms
    if { ${check_for_linux} && ${current_platform} == "Linux" } {
        return 1
    }

    # checking for Mac OS X platforms
    if { ${check_for_macosx} && ${current_platform} == "MacOS" } {
        return 1
    }

    # current platform is not equal to given as argument platform, return false
    return 0
}

# Procedure to regenerate summary log from logs of test cases
help testsummarize {
  Regenerate summary log in the test directory from logs of test cases.
  This can be necessary if test grids are executed separately (e.g. on
  different stations) or some grids have been re-executed.
  Use: testsummarize dir
}
proc testsummarize {dir} {
    global _test_case_regexp
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    if { ! [file isdirectory $dir] } {
        error "Error: \"$dir\" is not a directory"
    }

    # get summary statements from all test cases in one log
    set log {}

    # to avoid huge listing of logs, first find all subdirectories and iterate
    # by them, parsing log files in each subdirectory independently 
    foreach grid [glob -directory $dir -types d -tails */*] {
        foreach caselog [glob -nocomplain -directory [file join $dir $grid] -types f -tails *.log] {
            set file [file join $dir $grid $caselog]
            set nbfound 0
            set fd [open $file r]
            while { [gets $fd line] >= 0 } {
                if { [regexp $_test_case_regexp $line res grp grd cas status message] } {
                    if { "[file join $grid $caselog]" != "[file join $grp $grd ${cas}.log]" } { 
                        dlog add error "Error: $file contains status line for another test case ($line)"
                    }
                    lappend log $line
                    incr nbfound
                }
            }
            close $fd

            if { $nbfound != 1 } { 
                dlog add error "Error: $file contains $nbfound status lines, expected 1"
            }
        }
    }

    _log_summarize $dir $log "Summary regenerated from logs at [clock_format]"
    return
}

# Procedure to compare results of two runs of test cases
help testdiff {
  Compare results of two executions of tests (CPU times, ...)
  Use: testdiff dir1 dir2 [groupname [gridname]] [options...]
  Where dir1 and dir2 are directories containing logs of two test runs.
  dir1 (A) should point to NEW tests results to be verified and dir2 (B) to REFERENCE results.
  Allowed options are:
  -image [filename]: compare only images and save its in specified file (default 
                   name is <dir1>/diffimage-<dir2>.log)
  -cpu [filename]: compare only CPU and save it in specified file (default 
                   name is <dir1>/diffcpu-<dir2>.log)
  -memory [filename]: compare only memory and save it in specified file (default 
                   name is <dir1>/diffmemory-<dir2>.log)
  -save filename: save resulting log in specified file (default name is
                  <dir1>/diff-<dir2>.log); HTML log is saved with same name
                  and extension .html
  -status {same|ok|all}: filter cases for comparing by their status:
          same - only cases with same status are compared (default)
          ok   - only cases with OK status in both logs are compared
          all  - results are compared regardless of status
  -verbose level: 
          1 - output only differences 
          2 - output also list of logs and directories present in one of dirs only
          3 - (default) output also progress messages 
  -highlight_percent value: highlight considerable (>value in %) deviations
                            of CPU and memory (default value is 5%)
}
proc testdiff {dir1 dir2 args} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    if { "$dir1" == "$dir2" } {
        error "Input directories are the same"
    }

    ######################################################
    # check arguments
    ######################################################

    # treat options
    set logfile [file join $dir1 "diff-[file tail $dir2].log"]
    set logfile_image ""
    set logfile_cpu ""
    set logfile_memory ""
    set image false
    set cpu false
    set memory false
    set basename ""
    set save false
    set status "same"
    set verbose 3
    set highlight_percent 5
    for {set narg 0} {$narg < [llength $args]} {incr narg} {
        set arg [lindex $args $narg]
        # log file name
        if { $arg == "-save" } {
            incr narg
            if { $narg < [llength $args] && ! [regexp {^-} [lindex $args $narg]] } { 
                set logfile [lindex $args $narg]
            } else {
                error "Error: Option -save must be followed by log file name"
            } 
            set save true
            continue
        }
        
        # image compared log
        if { $arg == "-image" } {
            incr narg
            if { $narg < [llength $args] && ! [regexp {^-} [lindex $args $narg]] } { 
                set logfile_image [lindex $args $narg]
            } else {
                set logfile_image [file join $dir1 "diffimage-[file tail $dir2].log"]
                incr narg -1
            }
            set image true
            continue
        }
        
        # CPU compared log
        if { $arg == "-cpu" } {
            incr narg
            if { $narg < [llength $args] && ! [regexp {^-} [lindex $args $narg]] } { 
                set logfile_cpu [lindex $args $narg]
            } else {
                set logfile_cpu [file join $dir1 "diffcpu-[file tail $dir2].log"]
                incr narg -1
            }
            set cpu true
            continue
        }
        
        # memory compared log
        if { $arg == "-memory" } {
            incr narg
            if { $narg < [llength $args] && ! [regexp {^-} [lindex $args $narg]] } { 
                set logfile_memory [lindex $args $narg]
            } else {
                set logfile_memory [file join $dir1 "diffmemory-[file tail $dir2].log"]
                incr narg -1
            }
            set memory true
            continue
        }
        
        # status filter
        if { $arg == "-status" } {
            incr narg
            if { $narg < [llength $args] && ! [regexp {^-} [lindex $args $narg]] } { 
                set status [lindex $args $narg]
            } else {
                set status ""
            }
            if { "$status" != "same" && "$status" != "all" && "$status" != "ok" } {
                error "Error: Option -status must be followed by one of \"same\", \"all\", or \"ok\""
            }
            continue
        }

        # verbose level
        if { $arg == "-verbose" } {
            incr narg
            if { $narg < [llength $args] && ! [regexp {^-} [lindex $args $narg]] } { 
                set verbose [expr [lindex $args $narg]]
            } else {
                error "Error: Option -verbose must be followed by integer verbose level"
            }
            continue
        }

        # highlight_percent
        if { $arg == "-highlight_percent" } {
            incr narg
            if { $narg < [llength $args] && ! [regexp {^-} [lindex $args $narg]] } { 
                set highlight_percent [expr [lindex $args $narg]]
            } else {
                error "Error: Option -highlight_percent must be followed by integer value"
            }
            continue
        }

        if { [regexp {^-} $arg] } {
            error "Error: unsupported option \"$arg\""
        }

        # non-option arguments form a subdirectory path
        set basename [file join $basename $arg]
    }
    
    if {$image != false || $cpu != false || $memory != false} {
        if {$save != false} {
            error "Error: Option -save can not be used with image/cpu/memory options"
        }
    }

    # run diff procedure (recursive)
    _test_diff $dir1 $dir2 $basename $image $cpu $memory $status $verbose log log_image log_cpu log_memory
    
    # save result to log file
    if {$image == false && $cpu == false && $memory == false} {
        if { "$logfile" != "" } {
            _log_save $logfile [join $log "\n"]
            _log_html_diff "[file rootname $logfile].html" $log $dir1 $dir2 ${highlight_percent}
            dlog add info "Log is saved to $logfile (and .html)"
        }
    } else {
        foreach mode {image cpu memory} {
            if {"[set logfile_${mode}]" != ""} {
                _log_save "[set logfile_${mode}]" [join "[set log_${mode}]" "\n"]
                _log_html_diff "[file rootname [set logfile_${mode}]].html" "[set log_${mode}]" $dir1 $dir2 ${highlight_percent}
                dlog add info "Log (${mode}) is saved to [set logfile_${mode}] (and .html)"
            }
        }
    }
    return
}

# Procedure to locate data file for test given its name.
# The search is performed assuming that the function is called
# from the test case script; the search order is:
# - subdirectory "data" of the test script (grid) folder
# - subdirectories in environment variable ASI_TEST_DATA
# - subdirectory set by datadir command
# If file is not found, raises Tcl error.
proc locate_data_file {filename} {
    global env groupname gridname casename
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    # check if the file is located in the subdirectory data of the script dir
    set scriptfile [info script]
    if { "$scriptfile" != "" } {
        set path [file join [file dirname "$scriptfile"] data "$filename"]
        if { [file exists "$path"] } {
            return [file normalize "$path"]
        }
    }

    # check sub-directories in paths indicated by ASI_TEST_DATA
    if { [info exists env(ASI_TEST_DATA)] } {
        foreach dir [_split_path $env(ASI_TEST_DATA)] {
            set dir [list "$dir"]
            while {[llength "$dir"] != 0} {
                set name [lindex "$dir" 0]
                set dir  [lrange "$dir" 1 end]

                # skip directories starting with dot
                set aTail [file tail "$name"]
                if { [regexp {^[.]} "$aTail"] } { continue }
                if { [file exists "$name/$filename"] } {
                    return [file normalize "$name/$filename"]
                }
                eval lappend dir [glob -nocomplain -directory "$name" -type d *]
            }
        }
    }

    # check current datadir
    if { [file exists "[uplevel datadir]/$filename"] } {
        return [file normalize "[uplevel datadir]/$filename"]
    }

    # raise error
    error [join [list "File $filename could not be found" \
                      "(should be in paths indicated by ASI_TEST_DATA environment variable, " \
                      "or in subfolder data in the script directory)"] "\n"]
}

# Internal procedure to find test case indicated by group, grid, and test case names;
# returns:
# - dir: path to the base directory of the tests group
# - gridname: actual name of the grid
# - casefile: path to the test case script 
# if no such test is found, raises error with appropriate message
proc _get_test {group grid casename _dir _gridname _casefile} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    upvar $_dir dir
    upvar $_gridname gridname
    upvar $_casefile casefile

    global env
 
    # check that environment variable defining paths to test scripts is defined
    if { ! [info exists env(ASI_TEST_CASES)] || 
         [llength $env(ASI_TEST_CASES)] <= 0 } {
        error "Error: Environment variable ASI_TEST_CASES is not defined"
    }

    # iterate by all script paths
    foreach dir [_split_path $env(ASI_TEST_CASES)] {
        # protection against empty paths
        set dir [string trim $dir]
        if { $dir == "" } { continue }

        # check that directory exists
        if { ! [file isdirectory $dir] } {
            dlog add warning "Warning: directory $dir listed in ASI_TEST_CASES does not exist, skipped"
            continue
        }

        # check if test group with given name exists in this dir
        # if not, continue to the next test dir
        if { ! [file isdirectory $dir/$group] } { continue }

        # check that grid with given name (possibly alias) exists; stop otherwise
        set gridname $grid
        if { ! [file isdirectory $dir/$group/$gridname] } {
            # check if grid is named by alias rather than by actual name
            if { [file exists $dir/$group/grids.list] } {
                set fd [open $dir/$group/grids.list]
                while { [gets $fd line] >= 0 } {
                    if { [regexp "\[ \t\]*\\#.*" $line] } { continue }
                    if { [regexp "^$grid\[ \t\]*\(\[A-Za-z0-9_.-\]+\)\$" $line res gridname] } {
                        break
                    }
                }
                close $fd
            }
        }
        if { ! [file isdirectory $dir/$group/$gridname] } { continue }

        # get actual file name of the script; stop if it cannot be found
        set casefile $dir/$group/$gridname/$casename
        if { ! [file exists $casefile] } {
            # check if this grid is aliased to another one
            if { [file exists $dir/$group/$gridname/cases.list] } {
                set fd [open $dir/$group/$gridname/cases.list]
                if { [gets $fd line] >= 0 } {
                    set casefile [file normalize $dir/$group/$gridname/[string trim $line]/$casename]
                }
                close $fd
            }
        }
        if { [file exists $casefile] } { 
            # normal return
            return 
        }
    }

    # coming here means specified test is not found; report error
    error [join [list "Error: test case $group / $grid / $casename is not found in paths listed in variable" \
                      "ASI_TEST_CASES (current value is \"$env(ASI_TEST_CASES)\")"] "\n"]
}

# Internal procedure to run test case indicated by base directory,
# grid and grid names, and test case file path.
# The log can be obtained by command "dlog get".
proc _run_test {scriptsdir group gridname casefile script_text_var} {
    global env
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    # start timer
    uplevel dchrono _timer reset
    uplevel dchrono _timer start
    catch {uplevel meminfo h} membase

    # enable commands logging; switch to old-style mode if dlog command is not present
    set dlog_exists 1
    if { [catch {dlog reset}] } {
        set dlog_exists 0
    }

    if { $dlog_exists } {
        dlog reset
    }

    # evaluate test case 
    set tmp_imagedir 0
    if [catch {
        # set variables identifying test case
        uplevel set casename [file tail $casefile]
        uplevel set groupname $group
        uplevel set gridname $gridname
        uplevel set dirname  $scriptsdir

        # set path for saving of log and images (if not yet set) to temp dir
        if { ! [uplevel info exists imagedir] } {
            uplevel set test_image \$casename

            # create subdirectory in temp named after group and grid with timestamp
            set rootlogdir [_get_temp_dir]
        
            set imagedir "${group}-${gridname}-${::casename}-[clock_format %Y-%m-%dT%Hh%Mm%Ss]"
            set imagedir [file normalize ${rootlogdir}/$imagedir]

            if { [catch {file mkdir $imagedir}] || ! [file writable $imagedir] ||
                 ! [catch {glob -directory $imagedir *}] } {
                 # dlog add warning "Warning: Cannot create directory \"$imagedir\", or it is not empty; \"${rootlogdir}\" is used"
                set imagedir $rootlogdir
            }

            uplevel set imagedir \"$imagedir\"
            set tmp_imagedir 1
        }

        # Define paths.
        set group_begin "$group/begin"
        set grid_begin  "$group/$gridname/begin"
        set casepath    "$group/$gridname/${::casename}"
        set grid_end    "$group/$gridname/end"
        set group_end   "$group/end"

        set files_to_source [list "$group_begin" "$grid_begin" "$casepath" "$grid_end" "$group_end" ]

        # Grab script code.
        if { $script_text_var != "" } {
            upvar $script_text_var script_text

            set script_text ""

            foreach source_file $files_to_source {
                if { [file exists $scriptsdir/$source_file] } {
                    set fp_read [open "$scriptsdir/$source_file" r]
                    while { [gets $fp_read line] >= 0 } {
                        lappend script_text "$line"
                    }
                    close $fp_read
                }
            }
        }

        # Execute test scripts.
        foreach source_file $files_to_source {
            if { [file exists $scriptsdir/$source_file] } {
                dlog add info "Executing ../$source_file..."; flush stdout
                uplevel source -encoding utf-8 $scriptsdir/$source_file
            }
        }
    } res] {
        if { "$res" == "" } { set res "EMPTY" }

        dlog add error "Tcl exception is raised: ${::errorInfo}\n"
    }

    # stop cpulimit killer if armed by the test
    cpulimit

    # add memory and timing info
    set stats ""
    if { ! [catch {uplevel meminfo h} memuse] } {
        append stats "MEMORY DELTA: [expr ($memuse - $membase) / 1024] KiB\n"
    }
    uplevel dchrono _timer stop
    set time [uplevel dchrono _timer show]
    if { [regexp -nocase {CPU user time:[ \t]*([0-9.e-]+)} $time res cpu_usr] } {
        append stats "TOTAL CPU TIME: $cpu_usr sec"
    }

    dlog add info $stats

    # unset global vars
    uplevel unset casename groupname gridname dirname
    if { $tmp_imagedir } { uplevel unset imagedir test_image }
}

# Internal procedure to check log of test execution and decide if it passed or failed
proc _check_log {dir group gridname casename errors log {_summary {}} {_html_log {}}} {
    global env
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    if { $_summary != "" } { upvar $_summary summary }
    if { $_html_log != "" } { upvar $_html_log html_log }
    set summary {}
    set html_log {}
    set errors_log {}

    if [catch {

        # load definition of 'bad words' indicating test failure
        # note that rules are loaded in the order of decreasing priority (grid - group - common),
        # thus grid rules will override group ones
        set badwords {}
        foreach rulesfile [list $dir/$group/$gridname/parse.rules $dir/$group/parse.rules $dir/parse.rules] {
            if [catch {set fd [open $rulesfile r]}] { continue }
            while { [gets $fd line] >= 0 } {
                # skip comments and empty lines
                if { [regexp "\[ \t\]*\\#.*" $line] } { continue }
                if { [string trim $line] == "" } { continue }
                # extract regexp
                if { ! [regexp {^([^/]*)/([^/]*)/(.*)$} $line res status rexp comment] } { 
                    dlog add warning "Warning: cannot recognize parsing rule \"$line\" in file $rulesfile"
                    continue 
                }
                set status [string trim $status]
                if { $comment != "" } { append status " ([string trim $comment])" }
                set rexp [regsub -all {\\b} $rexp {\\y}] ;# convert regexp from Perl to Tcl style
                lappend badwords [list $status $rexp]
            }
            close $fd
        }
        if { [llength $badwords] <= 0 } { 
            dlog add warning "Warning: no definition of error indicators found (check files parse.rules)" 
        }

        # analyse log line-by-line
        set todos {} ;# TODO statements
        set requs {} ;# REQUIRED statements
        set todo_incomplete -1
        set status ""
        set dlog_args ""
        set severities { INFO NOTICE WARNING ERROR };
        foreach line [split $log "\n"] {
            # check if line defines specific treatment of some messages
            if [regexp -nocase {^[ \s]*\[WARNING\] TODO ([^:]*):(.*)$} $line res platforms pattern] {
                if { ! [regexp -nocase {\mAll\M} $platforms] && 
                     ! [regexp -nocase "\\m[checkplatform]\\M" $platforms] } {
                    lappend html_log [_html_highlight IGNORE $line]
                    continue ;# TODO statement is for another platform
                }

                # record TODOs that mark unstable cases
                if { [regexp {[\?]} $platforms] } {
                    set todos_unstable([llength $todos]) 1
                }

                # convert legacy regexps from Perl to Tcl style
                set pattern [regsub -all {\\b} [string trim $pattern] {\\y}]

                # special case: TODO TEST INCOMPLETE
                if { [string trim $pattern] == "TEST INCOMPLETE" } {
                    set todo_incomplete [llength $todos]
                }

                lappend todos [list $pattern [llength $html_log] $line]
                lappend html_log [_html_highlight BAD $line]
                continue
            }
            if [regexp -nocase {^[ \s]*\[NOTICE\] REQUIRED ([^:]*):[ \s]*(.*)$} $line res platforms pattern] {
                if { ! [regexp -nocase {\mAll\M} $platforms] && 
                     ! [regexp -nocase "\\m[checkplatform]\\M" $platforms] } {
                    lappend html_log [_html_highlight IGNORE $line]
                    continue ;# REQUIRED statement is for another platform
                }
                lappend requs [list $pattern [llength $html_log] $line]
                lappend html_log [_html_highlight OK $line]
                continue
            }

            # check for presence of required messages 
            set ismarked 0
            for {set i 0} {$i < [llength $requs]} {incr i} {
                set pattern [lindex $requs $i 0]
                if { [regexp $pattern $line] } {
                    incr required_count($i)
                    lappend html_log [_html_highlight OK $line]
                    set ismarked 1
                    continue
                }
            }
            if { $ismarked } {
                continue
            }

            # check for presence of messages indicating test result
            foreach bw $badwords {
                if { [regexp [lindex $bw 1] $line] } { 
                    # check if this is known bad case
                    set is_known 0
                    for {set i 0} {$i < [llength $todos]} {incr i} {
                        set pattern [lindex $todos $i 0]
                        if { [regexp $pattern $line] } {
                            set is_known 1
                            incr todo_count($i)
                            lappend html_log [_html_highlight BAD $line]
                            break
                        }
                    }

                    # if it is not in todo, define status
                    if { ! $is_known } {
                        set stat [lindex $bw 0 0]
                        if {$errors} {
                            lappend errors_log $line
                        }
                        lappend html_log [_html_highlight $stat $line]
                        if { $status == "" && $stat != "OK" && ! [regexp -nocase {^IGNOR} $stat] } {
                            set status [lindex $bw 0]
                            set dlog_args $_dlog_add_error
                        }
                    }
                    set ismarked 1
                    break
                }
            }

            # check for presence of messages indicating severity type
            if { ! $ismarked } {
                foreach sv $severities {
                    if { [regexp "\\\[$sv\\\]" $line dump] } {
                        lappend html_log [_html_set_text_color $sv $line]

                        set ismarked 1
                        break
                    }
                }
            }

            # Just a line.
            if { ! $ismarked } {
               lappend html_log $line
            }
        }

        # check for presence of TEST COMPLETED statement
        if { $status == "" && ! [regexp {TEST COMPLETED} $log] } {
            # check whether absence of TEST COMPLETED is known problem
            if { $todo_incomplete >= 0 } {
                incr todo_count($todo_incomplete)
            } else {
                set status "FAILED (no final message is found)"
                set dlog_args $_dlog_add_error
            }
        }

        # report test as failed if it doesn't contain required pattern
        if { $status == "" } {
            for {set i 0} {$i < [llength $requs]} {incr i} {
                if { ! [info exists required_count($i)] } {
                    set linenum [lindex $requs $i 1]
                    set html_log [lreplace $html_log $linenum $linenum [_html_highlight FAILED [lindex $requs $i 2]]]
                    set status "FAILED (REQUIRED statement no. [expr $i + 1] is not found)"
                    set dlog_args $_dlog_add_error
                }
            }
        }

        # check declared bad cases and diagnose possible improvement 
        # (bad case declared but not detected).
        # Note that absence of the problem marked by TODO with question mark
        # (unstable) is not reported as improvement.
        if { $status == "" } {
            for {set i 0} {$i < [llength $todos]} {incr i} {
                if { ! [info exists todos_unstable($i)] &&
                     (! [info exists todo_count($i)] || $todo_count($i) <= 0) } {
                    set linenum [lindex $todos $i 1]
                    set html_log [lreplace $html_log $linenum $linenum [_html_highlight IMPROVEMENT [lindex $todos $i 2]]]
                    set status "IMPROVEMENT (expected problem TODO no. [expr $i + 1] is not detected)"
                    set dlog_args $_dlog_add_notice
                    break;
                }
            }
        }

        # report test as known bad if at least one of expected problems is found
        if { $status == "" && [llength [array names todo_count]] > 0 } {
            set status "BAD (known problem)"
            set dlog_args $_dlog_add_warning
        }

        # report normal OK
        if { $status == "" } {
            set status "OK"
            set dlog_args $_dlog_add_info
        }

    } res] {
        set status "FAILED ($res)"
        set dlog_args $_dlog_add_error
    }

    # put final message
    _log_and_puts summary "CASE $group $gridname $casename: $status" $dlog_args
    set summary [join $summary "\n"]
    if {$errors} {
        foreach error $errors_log {
            _log_and_puts summary "  $error" $_dlog_add_error
        }
    }
    set html_log "[_html_highlight [lindex $status 0] $summary]\n[join $html_log \n]"
}

# Auxiliary procedure putting message to both cout and log variable (list)
proc _log_and_puts {logvar message severity} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    if { $logvar != "" } { 
        upvar $logvar log
        lappend log $message
    }

    dlog add $severity $message
}

# Auxiliary procedure to log result on single test case
proc _log_test_case {output logdir dir group grid casename logvar} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    upvar $logvar log
    set show_errors 0

    # check result and make HTML log
    _check_log $dir $group $grid $casename $show_errors $output summary html_log
    lappend log $summary

    # save log to file
    if { $logdir != "" } {
        _log_html $logdir/$group/$grid/$casename.html $html_log "../../styles.css" "test $group $grid $casename"
        _log_save $logdir/$group/$grid/$casename.log "$output\n$summary" "test $group $grid $casename"
    }

    # remove intermediate command file used to run test
    if { [file exists $logdir/$group/$grid/${casename}.tcl] } {
        file delete $logdir/$group/$grid/${casename}.tcl
    }

    # remove intermediate script file generated during run test
    if { [file exists $logdir/$group/$grid/${casename}.script] } {
        file delete $logdir/$group/$grid/${casename}.script
    }
}

# Auxiliary procedure to save log to file
proc _log_save {file log {title {}}} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    # create missing directories as needed
    catch {file mkdir [file dirname $file]}

    # try to open a file
    if [catch {set fd [open $file w]} res] {
        error "Error saving log file $file: $res"
    }
    
    # dump log and close
    puts $fd "$title\n"
    puts $fd $log
    close $fd
    return
}

# Auxiliary procedure to make a (relative if possible) URL to a file for 
# inclusion a reference in HTML log
proc _make_url {htmldir file} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    set htmlpath [file split [file normalize $htmldir]]
    set filepath [file split [file normalize $file]]
    for {set i 0} {$i < [llength $htmlpath]} {incr i} {
        if { "[lindex $htmlpath $i]" != "[lindex $filepath $i]" } {
            if { $i == 0 } { break }
            return "[string repeat "../" [expr [llength $htmlpath] - $i - 1]][eval file join [lrange $filepath $i end]]"
        }
    }

    # if relative path could not be made, return full file URL
    return "file://[file normalize $file]"
}

# Auxiliary procedure to save log to file
proc _log_html {file log styles {title {}}} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    # create missing directories as needed
    catch {file mkdir [file dirname $file]}

    # try to open a file
    if [catch {set fd [open $file w]} res] {
        error "Error saving log file $file: $res"
    }

    # print header
    puts $fd "<html><head><meta http-equiv='Content-Type' content='text/html; charset=utf-8'/>"

    # Custom font support.
    puts $fd "<link rel=\"preconnect\" href=\"https://fonts.googleapis.com\">"
    puts $fd "<link rel=\"preconnect\" href=\"https://fonts.gstatic.com\" crossorigin>"
    puts $fd "<link href=\"https://fonts.googleapis.com/css2?family=Sometype+Mono:ital,wght@0,400..700;1,400..700&display=swap\" rel=\"stylesheet\">"

    # Custom style support.
    puts $fd "<link rel=\"stylesheet\" href=\"$styles\">"

    # Grab images.
    #
    # They should have either PNG, GIF, or JPG extension,
    # and start with name of the test script, with optional suffix separated
    # by underscore or dash
    set imgbasename [file rootname [file tail $file]]
    set images [lsort [glob -nocomplain -directory [file dirname $file] -tails \
                             ${imgbasename}.gif   ${imgbasename}.png   ${imgbasename}.jpg \
                             ${imgbasename}_*.gif ${imgbasename}_*.png ${imgbasename}_*.jpg \
                             ${imgbasename}-*.gif ${imgbasename}-*.png ${imgbasename}-*.jpg]]

    # Grab gltf files.
    set gltfs [lsort [glob -nocomplain -directory [file dirname $file] -tails \
                             ${imgbasename}.gltf   ${imgbasename}.glb         \
                             ${imgbasename}_*.gltf ${imgbasename}_*.glb       \
                             ${imgbasename}-*.gltf ${imgbasename}-*.glb       ]]
    set has_gltf 0
    if { [llength $gltfs] > 0 } {
      set has_gltf 1

      # glTF viewer support.
      puts $fd "<meta charset=\"UTF-8\">"
      puts $fd "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
    }

    puts $fd "<title>$title</title></head>"

    puts $fd "<body><h1>$title</h1>"

    # glTF files have priority over images.
    if { $has_gltf } {
        puts $fd "<!-- Import the model-viewer web component script -->"
        puts $fd "<script type=\"module\" src=\"https://ajax.googleapis.com/ajax/libs/model-viewer/4.0.0/model-viewer.min.js\"></script>"

        foreach gltf $gltfs {
            puts $fd "<!-- The model-viewer element -->"
            puts $fd "<model-viewer "
            puts $fd "src=\"$gltf\" "
            puts $fd "alt=\"[file tail $gltf]\" "
            puts $fd "shadow-intensity=\"1\" "
            puts $fd "camera-controls "
            puts $fd "ar>"
            puts $fd "</model-viewer>"
            puts $fd "\n"
        }
    } else {
        foreach img $images {
            puts $fd "<p>[file tail $img]<br><a href=\"$img\"><img class=\"screenshot\" src=\"$img\"/></a></p>"
        }
    }

    # print log body
    puts $fd "<pre>"

    foreach line [split $log "\n"] {
        puts $fd $line
    }

    puts $fd "</pre>"

    # print script
    if { [file exists "[file rootname $file].script"] } {
        puts $fd "<tt><em>Script:</em></tt>\n"

        puts $fd "<pre class='code'>"

        set script_fd [open "[file rootname $file].script" r]
        while { [gets $script_fd line] >= 0 } {
            puts $fd $line
        }
        close $script_fd

        puts $fd "</pre>"
    }

    puts $fd "</body></html>"

    close $fd
    return
}

# Auxiliary method to make text with HTML highlighting according to status
proc _html_color {status} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    # choose a color for the cell according to result
    if { $status == "OK" } { 
        return var(--case-ok-color)
    } elseif { [regexp -nocase {^FAIL} $status] } { 
        return var(--case-failed-color)
    } elseif { [regexp -nocase {^BAD} $status] } { 
        return var(--case-bad-color)
    } elseif { [regexp -nocase {^IMP} $status] } { 
        return var(--case-impovement-color)
    } elseif { [regexp -nocase {^SKIP} $status] } { 
        return var(--case-skipped-color)
    } elseif { [regexp -nocase {^IGNOR} $status] } { 
        return var(--case-ignored-color)
    } else {
        dlog add warning "Warning: no color defined for status $status, using red as if FAILED"
        return red
    }
}

# Auxiliary method to make colored text with HTML highlighting according to severity type
proc _html_text_color {severity} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    # choose a color for the cell according to severity
    if { [regexp -nocase {^INFO} $severity] } { 
        return var(--info-color)
    } elseif { [regexp -nocase {^NOTICE} $severity] } { 
        return var(--notice-color)
    } elseif { [regexp -nocase {^WARNING} $severity] } { 
        return var(--warning-color)
    } elseif { [regexp -nocase {^ERROR} $severity] } { 
        return var(--error-color)
    } else {
        dlog add warning "Warning: no color defined for severity $severity, using white as if INFO"
        return var(--info-color)
    }
}

# Format text line in HTML to be colored according to the status
proc _html_highlight {status line} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    return "<table><tr><td style=\"color: var(--background-color);background-color: [_html_color $status];\">$line</td></tr></table>"
}

# Format text line in HTML to be colored according to the severity
proc _html_set_text_color {severity line} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    return "<span style=\"color: [_html_text_color $severity];\">$line</span>"
}

# Internal procedure to generate HTML page presenting log of the tests
# execution in tabular form, with links to reports on individual cases
proc _log_html_summary {logdir log totals regressions improvements skipped total_time} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning
    global _test_case_regexp

    # create missing directories as needed
    file mkdir $logdir

    # try to open a file and start HTML
    if [catch {set fd [open $logdir/summary.html w]} res] {
        error "Error creating log file: $res"
    }

    # create styles css file.
    _generate_style_css "$logdir/styles.css"

    # write HRML header, including command to refresh log if still in progress
    puts $fd "<html><head><meta http-equiv='Content-Type' content='text/html; charset=utf-8'/>"

    # Custom font support.
    puts $fd "<link rel=\"preconnect\" href=\"https://fonts.googleapis.com\">"
    puts $fd "<link rel=\"preconnect\" href=\"https://fonts.gstatic.com\" crossorigin>"
    puts $fd "<link href=\"https://fonts.googleapis.com/css2?family=Sometype+Mono:ital,wght@0,400..700;1,400..700&display=swap\" rel=\"stylesheet\">"

    # Custom style support.
    puts $fd "<link rel=\"stylesheet\" href=\"./styles.css\">"

    puts $fd "<title>Tests summary</title>"
    if { $total_time == "" } {
        puts $fd "<meta http-equiv=\"refresh\" content=\"10\">"
    }
    puts $fd "<meta http-equiv=\"pragma\" content=\"NO-CACHE\">"
    puts $fd "</head><body>"

    # put summary
    set legend(OK)          "Test passed OK"
    set legend(FAILED)      "Test failed (regression)"
    set legend(BAD)         "Known problem"
    set legend(IMPROVEMENT) "Possible improvement (expected problem not detected)"
    set legend(SKIPPED)     "Test skipped due to lack of data file"
    puts $fd "<h1><a href=\"https://analysissitus.org\">Analysis Situs</a> Testing Summary</h1><table cellspacing=5 cellpadding=5>"
    foreach nbstat $totals {
        set status [lindex $nbstat 1]
        if { [info exists legend($status)] } { 
            set comment $legend($status) 
        } else {
            set comment "User-defined status"
        }
        puts $fd "<tr style=\"color: var(--info-color);\"><td class=\"code-cell\" style=\"color: black; background-color: [_html_color $status];\">$status</td><td align=\"right\">[lindex $nbstat 0]</td><td><tt>$comment</tt></td></tr>"
    }
    puts $fd "</table>"

    # time stamp and elapsed time info
    puts $fd "<p><tt>Generated on [clock_format %Y-%m-%d %H:%M:%S] on [info hostname]\n</tt><p>"
    if { $total_time != "" } {
        puts $fd "<tt>"
        puts $fd [join [split $total_time "\n"] "<p>"]
        puts $fd "</tt>"
    } else {
        puts $fd "<p><tt>NOTE: This is intermediate summary; the tests are still running! This page will refresh automatically until tests are finished.</tt>"
    }
   
    # print regressions and improvements
    foreach featured [list $regressions $improvements $skipped] {
        if { [llength $featured] <= 1 } { continue }
        set status [string trim [lindex $featured 0] { :}]
        puts $fd "<h2>$status</h2>"
        puts $fd "<table style=\"margin-left: 50px;\">"
        set groupgrid ""
        foreach test [lrange $featured 1 end] {
            if { ! [regexp {^(.*)\s+([\w\-.]+)$} $test res gg name] } {
                set gg UNKNOWN
                set name "Error building short list; check details"
            }
            if { $gg != $groupgrid } {
                if { $groupgrid != "" } { puts $fd "</tr>" }
                set groupgrid $gg
                puts $fd "<tr><td class=\"code-cell\">$gg</td>"
            }
            puts $fd "<td class=\"code-cell\" style=\"background-color: [_html_color $status];\"><a class=\"cell\" href=\"[regsub -all { } $gg /]/${name}.html\">$name</a></td>"
        }
        if { $groupgrid != "" } { puts $fd "</tr>" }
        puts $fd "</table>"
    }

    # put detailed log with TOC
    puts $fd "<hr><h1>Analysis Situs Testing Details</h1>"
    puts $fd "<div class=\"navigation\" style=\"float:right;\">"

    # process log line-by-line
    set group {}
    set letter {}
    set body {}
    foreach line [lsort -dictionary $log] {
        # check that the line is case report in the form "CASE group grid name: result (explanation)"
        if { ! [regexp $_test_case_regexp $line res grp grd casename result message] } {
            continue
        }

        # start new group
        if { $grp != $group } {
            if { $letter != "" } { lappend body "</tr></table>" }
            set letter {}
            set group $grp
            set grid {}
            puts $fd "<a href=\"#$group\">$group</a><br>"
            lappend body "<h2><span id=\"$group\">Group $group</span></h2>"
        }

        # start new grid
        if { $grd != $grid } {
            if { $letter != "" } { lappend body "</tr></table>" }
            set letter {}
            set grid $grd
            puts $fd "&nbsp;&nbsp;&nbsp;&nbsp;<a href=\"#$group-$grid\">$grid</a><br>"
            lappend body "<h3><span id=\"$group-$grid\">Grid $group $grid</span></h3>"
        }

        # check if test case name is <letter><digit>; 
        # if not, set alnum to period "." to recognize non-standard test name
        if { ! [regexp {\A([A-Za-z]{1,2})([0-9]{1,2})\Z} $casename res alnum number] &&
             ! [regexp {\A([A-Za-z0-9]+)_([0-9]+)\Z} $casename res alnum number] } {
            set alnum $casename
        }

        # start new row when letter changes or for non-standard names
        if { $alnum != $letter || $alnum == "." } {
            if { $letter != "" } { 
                lappend body "</tr><tr>" 
            } else {
                lappend body "<table><tr>"
            }
            set letter $alnum
        }    

        lappend body "<td class=\"code-cell\" style=\"background-color: [_html_color $result];\"><a class=\"cell\" href=\"$group/$grid/${casename}.html\">$casename</a></td>"
    }
    puts $fd "</div>\n[join $body "\n"]</tr></table>"

    # add remaining lines of log as plain text
    puts $fd "<h2>Plain text messages</h2>\n<pre>"
    foreach line $log {
        if { ! [regexp $_test_case_regexp $line] } {
            puts $fd "$line"
        }
    }
    puts $fd "</pre>"

    # close file and exit
    puts $fd "</body>"
    close $fd
    return
}

# Procedure to dump summary logs of tests
proc _log_summarize {logdir log {total_time {}}} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    # sort log records alphabetically to have the same behavior on Linux and Windows 
    # (also needed if tests are run in parallel)
    set loglist [lsort -dictionary $log]

    # classify test cases by status
    foreach line $loglist {
        if { [regexp {^CASE ([^:]*): ([[:alnum:]]+).*$} $line res caseid status] } {
            lappend stat($status) $caseid
        }
    }
    set totals {}
    set improvements {Improvements:}
    set regressions {Failed:}
    set skipped {Skipped:}
    if { [info exists stat] } {
        foreach status [lsort [array names stat]] {
            lappend totals [list [llength $stat($status)] $status]

            # separately count improvements (status starting with IMP), skipped (status starting with SKIP) and regressions (all except IMP, OK, BAD, and SKIP)
            if { [regexp -nocase {^IMP} $status] } {
                eval lappend improvements $stat($status)
            } elseif { [regexp -nocase {^SKIP} $status] } {
                eval lappend skipped $stat($status)
            } elseif { $status != "OK" && ! [regexp -nocase {^BAD} $status] && ! [regexp -nocase {^SKIP} $status] } {
                eval lappend regressions $stat($status)
            }
        }
    }

    # if time is specified, add totals
    if { $total_time != "" } {
        if { [llength $improvements] > 1 } {
            _log_and_puts log [join $improvements "\n  "] $_dlog_add_warning
        }
        if { [llength $regressions] > 1 } {
            _log_and_puts log [join $regressions "\n  "] $_dlog_add_error
        }
        if { [llength $skipped] > 1 } {
            _log_and_puts log [join $skipped "\n  "] $_dlog_add_warning
        }
        if { [llength $improvements] == 1 && [llength $regressions] == 1 } {
            _log_and_puts log "\n<b>No regressions</b>" $_dlog_add_notice
        }
        _log_and_puts log "\n<b>Total cases: [join $totals {, }]</b>\n" $_dlog_add_notice
        _log_and_puts log $total_time $_dlog_add_info
    }

    # save log to files
    if { $logdir != "" } {
        _log_html_summary $logdir $log $totals $regressions $improvements $skipped $total_time
        _log_save $logdir/tests.log [join $log "\n"] "Tests summary"
    }

    return
}

# Internal procedure to generate XML log in JUnit style, for further
# consumption by Jenkins or similar systems.
#
# The output is intended to conform to XML schema supported by Jenkins found at
# https://svn.jenkins-ci.org/trunk/hudson/dtkit/dtkit-format/dtkit-junit-model/src/main/resources/com/thalesgroup/dtkit/junit/model/xsd/junit-4.xsd
#
# The mapping of the fields is inspired by annotated schema of Apache Ant JUnit XML format found at
# http://windyroad.org/dl/Open%20Source/JUnit.xsd
proc _log_xml_summary {logdir filename log include_cout} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning
    global _test_case_regexp

    catch {file mkdir [file dirname $filename]}

    # try to open a file and start XML
    if [catch {set fd [open $filename w]} res] {
        error "Error creating XML summary file $filename: $res"
    }
    puts $fd "<?xml version='1.0' encoding='utf-8'?>"
    puts $fd "<testsuites>"

    # prototype for command to generate test suite tag
    set time_and_host "timestamp=\"[clock_format '%Y-%m-%dT%H:%M:%S']\" hostname=\"[info hostname]\""
    set cmd_testsuite {puts $fd "<testsuite name=\"$group $grid\" tests=\"$nbtests\" failures=\"$nbfail\" errors=\"$nberr\" time=\"$time\" skipped=\"$nbskip\" $time_and_host>\n$testcases\n</testsuite>\n"}

    # sort log and process it line-by-line
    set group {}
    foreach line [lsort -dictionary $log] {
        # check that the line is case report in the form "CASE group grid name: result (explanation)"
        if { ! [regexp $_test_case_regexp $line res grp grd casename result message] } {
            continue
        }
        set message [string trim $message " \t\r\n()"]

        # start new testsuite for each grid
        if { $grp != $group || $grd != $grid } {

            # write previous test suite
            if [info exists testcases] { eval $cmd_testsuite }

            set testcases {}
            set nbtests 0
            set nberr 0
            set nbfail 0
            set nbskip 0
            set time 0.

            set group $grp
            set grid $grd
        }

        incr nbtests
 
        # parse test log and get its CPU time
        set testout {}
        set add_cpu {}
        if { [catch {set fdlog [open $logdir/$group/$grid/${casename}.log r]} ret] } { 
            dlog add error "cannot open $logdir/$group/$grid/${casename}.log: $ret"
        } else {
            while { [gets $fdlog logline] >= 0 } {
                if { $include_cout } {
                    append testout "$logline\n"
                }
                if [regexp -nocase {TOTAL CPU TIME:\s*([\d.]+)\s*sec} $logline res cpu] {
                    set add_cpu " time=\"$cpu\""
                    set time [expr $time + $cpu]
                }
            }
            close $fdlog
        }
        if { ! $include_cout } {
            set testout "$line\n"
        }

        # record test case with its output and status
        # Mapping is: SKIPPED, BAD, and OK to OK, all other to failure
        append testcases "\n  <testcase name=\"$casename\"$add_cpu status=\"$result\">\n"
        append testcases "\n    <system-out>\n$testout    </system-out>"
        if { $result != "OK" } {
            if { [regexp -nocase {^SKIP} $result] } {
                incr nberr
                append testcases "\n    <error name=\"$result\" message=\"$message\"/>"
            } elseif { [regexp -nocase {^BAD} $result] } {
                incr nbskip
                append testcases "\n    <skipped>$message</skipped>"
            } else {
                incr nbfail
                append testcases "\n    <failure name=\"$result\" message=\"$message\"/>"
            }
        }
        append testcases "\n  </testcase>"
    }

    # write last test suite
    if [info exists testcases] { eval $cmd_testsuite }

    # the end
    puts $fd "</testsuites>"
    close $fd
    return
}

# Auxiliary procedure to split path specification (usually defined by
# environment variable) into list of directories or files
proc _split_path {pathspec} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning
    global tcl_platform

    # first replace all \ (which might occur on Windows) by /  
    regsub -all "\\\\" $pathspec "/" pathspec

    # split path by platform-specific separator
    return [split $pathspec [_path_separator]]
}

# Auxiliary procedure to define platform-specific separator for directories in
# path specification
proc _path_separator {} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning
    global tcl_platform

    # split path by platform-specific separator
    if { $tcl_platform(platform) == "windows" } {
        return ";"
    } else {
        return ":"
    }
}

# Procedure to make a diff and common of two lists
proc _list_diff {list1 list2 _in1 _in2 _common} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    upvar $_in1 in1
    upvar $_in2 in2
    upvar $_common common

    set in1 {}
    set in2 {}
    set common {}
    foreach item $list1 {
        if { [lsearch -exact $list2 $item] >= 0 } {
            lappend common $item
        } else {
            lappend in1 $item
        }
    }
    foreach item $list2 {
        if { [lsearch -exact $common $item] < 0 } {
            lappend in2 $item
        }
    }
    return
}

# procedure to load a file to Tcl string
proc _read_file {filename} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    set fd [open $filename r]
    set result [read -nonewline $fd]
    close $fd
    return $result
}

# procedure to construct name for the mage diff file
proc _diff_img_name {dir1 dir2 casepath imgfile} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    return [file join $dir1 $casepath "diff-[file tail $dir2]-$imgfile"]
}

# auxiliary procedure to produce string comparing two values
proc _diff_show_ratio {value1 value2} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    if {[expr double ($value2)] == 0.} {
        return "$value1 / $value2"
    } else {
        return "$value1 / $value2 \[[format "%+5.2f%%" [expr 100 * ($value1 - $value2) / double($value2)]]\]"
    }
}

# auxiliary procedure to produce string comparing two values, where first value is a portion of second
proc _diff_show_positive_ratio {value1 value2} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    if {[expr double ($value2)] == 0.} {
        return "$value1 / $value2"
    } else {
        return "$value1 / $value2 \[[format "%4.2f%%" [expr 100 * double($value1) / double($value2)]]\]"
    }
}

# procedure to check cpu user time
proc _check_time {regexp_msg} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    upvar log log
    upvar log1 log1
    upvar log2 log2
    upvar log_cpu log_cpu
    upvar cpu cpu
    upvar basename basename
    upvar casename casename
    set time1_list [dict create]
    set time2_list [dict create]
    set cpu_find UNDEFINED

    foreach line1 [split $log1 "\n"] {
        if { [regexp "${regexp_msg}" $line1 dump chronometer_name cpu_find] } {
            dict set time1_list "${chronometer_name}" "${cpu_find}"
        }
    }

    foreach line2 [split $log2 "\n"] {
        if { [regexp "${regexp_msg}" $line2 dump chronometer_name cpu_find] } {
            dict set time2_list "${chronometer_name}" "${cpu_find}"
        }
    }

    if { [llength [dict keys $time1_list]] != [llength [dict keys $time2_list]] } {
        dlog add error "number of dchrono/chrono COUNTER are different in the same test cases"
    } else {
        foreach key [dict keys $time1_list] {
            set time1 [dict get $time1_list $key]
            set time2 [dict get $time2_list $key]

            # compare CPU user time with 10% precision (but not less 0.5 sec)
            if { [expr abs ($time1 - $time2) > 0.5 + 0.05 * abs ($time1 + $time2)] } {
                if {$cpu != false} {
                    _log_and_puts log_cpu "COUNTER $key: [split $basename /] $casename: [_diff_show_ratio $time1 $time2]" $_dlog_add_info
                } else {
                    _log_and_puts log "COUNTER $key: [split $basename /] $casename: [_diff_show_ratio $time1 $time2]" $_dlog_add_info
                }
            }
        }
    }
}

# Procedure to compare results of two runs of test cases
proc _test_diff {dir1 dir2 basename image cpu memory status verbose _logvar _logimage _logcpu _logmemory {_statvar ""}} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    upvar $_logvar log
    upvar $_logimage log_image
    upvar $_logcpu log_cpu
    upvar $_logmemory log_memory

    # make sure to load diffimage command
    # uplevel pload VISUALIZATION

    # prepare variable (array) for collecting statistics
    if { "$_statvar" != "" } {
        upvar $_statvar stat
    } else {
        set stat(cpu1) 0
        set stat(cpu2) 0
        set stat(mem1) 0
        set stat(mem2) 0
        set stat(img1) 0
        set stat(img2) 0
        set log {}
        set log_image {}
        set log_cpu {}
        set log_memory {}
    }

    # first check subdirectories
    set path1 [file join $dir1 $basename]
    set path2 [file join $dir2 $basename]
    set list1 [glob -directory $path1 -types d -tails -nocomplain *]
    set list2 [glob -directory $path2 -types d -tails -nocomplain *]
    if { [llength $list1] >0 || [llength $list2] > 0 } {
        _list_diff $list1 $list2 in1 in2 common
        if { "$verbose" > 1 } {
            if { [llength $in1] > 0 } { _log_and_puts log "Only in $path1: $in1" $_dlog_add_info }
            if { [llength $in2] > 0 } { _log_and_puts log "Only in $path2: $in2" $_dlog_add_info }
        }
        foreach subdir $common {
            if { "$verbose" > 2 } {
                _log_and_puts log "Checking [file join $basename $subdir]" $_dlog_add_info
            }
            _test_diff $dir1 $dir2 [file join $basename $subdir] $image $cpu $memory $status $verbose log log_image log_cpu log_memory stat
        }
    } else {
        # check log files (only if directory has no subdirs)
        set list1 [glob -directory $path1 -types f -tails -nocomplain *.log]
        set list2 [glob -directory $path2 -types f -tails -nocomplain *.log]
        _list_diff $list1 $list2 in1 in2 common
        if { "$verbose" > 1 } {
            if { [llength $in1] > 0 } { _log_and_puts log "Only in $path1: $in1" $_dlog_add_info }
            if { [llength $in2] > 0 } { _log_and_puts log "Only in $path2: $in2" $_dlog_add_info }
        }
        set gcpu1 0
        set gcpu2 0
        set gmem1 0
        set gmem2 0
        foreach logfile $common {
            # load two logs
            set log1 [_read_file [file join $dir1 $basename $logfile]]
            set log2 [_read_file [file join $dir2 $basename $logfile]]
            set casename [file rootname $logfile]
            
            # check execution statuses
            if {$image == false && $cpu == false && $memory == false} {
                set status1 UNDEFINED
                set status2 UNDEFINED
                if { ! [regexp {CASE [^:]*:\s*([\w]+)} $log1 res1 status1] ||
                    ! [regexp {CASE [^:]*:\s*([\w]+)} $log2 res2 status2] ||
                    "$status1" != "$status2" } {
                    _log_and_puts log "STATUS [split $basename /] $casename: $status1 / $status2" $_dlog_add_info
                    # if test statuses are different, further comparison makes 
                    # no sense unless explicitly requested
                    if { "$status" != "all" } {
                        continue
                    }
                }
                if { "$status" == "ok" && "$status1" != "OK" } { 
                    continue
                }
            }

            if { ! $image } {
                # check CPU user time in test cases
                set checkCPURegexp "COUNTER (.+): (\[-0-9.+eE\]+)"
                if { [regexp "${checkCPURegexp}" $log1] &&
                     [regexp "${checkCPURegexp}" $log2] } {
                  _check_time "${checkCPURegexp}"
                }
            }
            
            # check CPU times
            if {$cpu != false || ($image == false && $cpu == false && $memory == false)} {
                set cpu1 UNDEFINED
                set cpu2 UNDEFINED
                if { [regexp {TOTAL CPU TIME:\s*([\d.]+)} $log1 res1 cpu1] &&
                     [regexp {TOTAL CPU TIME:\s*([\d.]+)} $log2 res1 cpu2] } {
                    set stat(cpu1) [expr $stat(cpu1) + $cpu1]
                    set stat(cpu2) [expr $stat(cpu2) + $cpu2]
                    set gcpu1 [expr $gcpu1 + $cpu1]
                    set gcpu2 [expr $gcpu2 + $cpu2]

                    # compare CPU times with 10% precision (but not less 0.5 sec)
                    if { [expr abs ($cpu1 - $cpu2) > 0.5 + 0.05 * abs ($cpu1 + $cpu2)] } {
                        if {$cpu != false} {
                            _log_and_puts log_cpu "CPU [split $basename /] $casename: [_diff_show_ratio $cpu1 $cpu2]" $_dlog_add_info
                        } else {
                            _log_and_puts log "CPU [split $basename /] $casename: [_diff_show_ratio $cpu1 $cpu2]" $_dlog_add_info
                        }
                    }
                }
            }

            # check memory delta
            if {$memory != false || ($image == false && $cpu == false && $memory == false)} {
                set mem1 UNDEFINED
                set mem2 UNDEFINED
                if { [regexp {MEMORY DELTA:\s*([\d.]+)} $log1 res1 mem1] &&
                     [regexp {MEMORY DELTA:\s*([\d.]+)} $log2 res1 mem2] } {
                    set stat(mem1) [expr $stat(mem1) + $mem1]
                    set stat(mem2) [expr $stat(mem2) + $mem2]
                    set gmem1 [expr $gmem1 + $mem1]
                    set gmem2 [expr $gmem2 + $mem2]

                    # compare memory usage with 10% precision (but not less 16 KiB)
                    if { [expr abs ($mem1 - $mem2) > 16 + 0.05 * abs ($mem1 + $mem2)] } {
                        if {$memory != false} {
                            _log_and_puts log_memory "MEMORY [split $basename /] $casename: [_diff_show_ratio $mem1 $mem2]" $_dlog_add_info
                        } else {
                            _log_and_puts log "MEMORY [split $basename /] $casename: [_diff_show_ratio $mem1 $mem2]" $_dlog_add_info
                        }
                    }
                }
            }

            # check images
            if {$image != false || ($image == false && $cpu == false && $memory == false)} {
                set aCaseDiffColorTol 0
                if { [regexp {IMAGE_COLOR_TOLERANCE:\s*([\d.]+)} $log1 res1 imgtol1] } { set aCaseDiffColorTol $imgtol1 }
                set imglist1 [glob -directory $path1 -types f -tails -nocomplain ${casename}.{png,gif} ${casename}-*.{png,gif} ${casename}_*.{png,gif}]
                set imglist2 [glob -directory $path2 -types f -tails -nocomplain ${casename}.{png,gif} ${casename}-*.{png,gif} ${casename}_*.{png,gif}]
                _list_diff $imglist1 $imglist2 imgin1 imgin2 imgcommon
                if { "$verbose" > 1 } {
                    # Differences in image lists might reflect changes in test case or in list of tests (new/removed test cases),
                    # but might also reflect image dump failures.
                    if { [llength $imgin1] > 0 } {
                        set stat(img1) [expr $stat(img1) + [llength $imgin1]]
                        set stat(img2) [expr $stat(img2) + [llength $imgin1]]
                        if {$image != false} {
                            _log_and_puts log_image "Only in $path1: $imgin1" $_dlog_add_info
                        } else {
                            _log_and_puts log "Only in $path1: $imgin1" $_dlog_add_info
                        }
                    }
                    if { [llength $imgin2] > 0 } {
                        set stat(img1) [expr $stat(img1) + [llength $imgin2]]
                        if {$image != false} {
                            _log_and_puts log_image "Only in $path2: $imgin2" $_dlog_add_info
                        } else {
                            _log_and_puts log "Only in $path2: $imgin2" $_dlog_add_info
                        }
                    }
                }

                # foreach imgfile $imgcommon {
                #     set stat(img2) [expr $stat(img2) + 1]
                #     # if { $verbose > 1 } { _log_and_puts log "Checking [split basename /] $casename: $imgfile"  $_dlog_add_info }
                #     set diffile [_diff_img_name $dir1 $dir2 $basename $imgfile]
                #     if { [catch {diffimage [file join $dir1 $basename $imgfile] \
                #                            [file join $dir2 $basename $imgfile] \
                #                            -toleranceOfColor 0.0 -blackWhite off -borderFilter off $diffile} diff] } {
                #         set stat(img1) [expr $stat(img1) + 1]
                #         if {$image != false} {
                #             _log_and_puts log_image "IMAGE [split $basename /] $casename: $imgfile cannot be compared" $_dlog_add_info
                #         } else {
                #             _log_and_puts log "IMAGE [split $basename /] $casename: $imgfile cannot be compared" $_dlog_add_info
                #         }
                #         file delete -force $diffile ;# clean possible previous result of diffimage
                #     } elseif { $diff != 0 } {
                #         set diff [string trimright $diff \n]
                #         if {$aCaseDiffColorTol != 0} {
                #             # retry with color tolerance
                #             if { [catch {diffimage [file join $dir1 $basename $imgfile] \
                #                                    [file join $dir2 $basename $imgfile] \
                #                                    -toleranceOfColor $aCaseDiffColorTol -blackWhite off -borderFilter off $diffile} diff2] } {
                #                 set stat(img1) [expr $stat(img1) + 1]
                #                 if {$image != false} {
                #                     _log_and_puts log_image "IMAGE [split $basename /] $casename: $imgfile cannot be compared" $_dlog_add_info
                #                 } else {
                #                     _log_and_puts log "IMAGE [split $basename /] $casename: $imgfile cannot be compared" $_dlog_add_info
                #                 }
                #                 continue
                #             } elseif { $diff2 == 0 } {
                #                 # exclude image diff within tolerance but still keep info in the log
                #                 set toLogImageCase false
                #                 file delete -force $diffile
                #                 set stat(img1) [expr $stat(img1) + 1]
                #                 if {$image != false} {
                #                     _log_and_puts log_image "IMAGE [split $basename /] $casename: $imgfile is similar \[$diff different pixels\]" $_dlog_add_info
                #                 } else {
                #                     _log_and_puts log "IMAGE [split $basename /] $casename: $imgfile is similar \[$diff different pixels\]" $_dlog_add_info
                #                 }
                #                 continue
                #             }
                #         }
                # 
                #         set stat(img1) [expr $stat(img1) + 1]
                #         if {$image != false} {
                #             _log_and_puts log_image "IMAGE [split $basename /] $casename: $imgfile differs \[$diff different pixels\]" $_dlog_add_info
                #         } else {
                #             _log_and_puts log "IMAGE [split $basename /] $casename: $imgfile differs \[$diff different pixels\]" $_dlog_add_info
                #         }
                #     } else {
                #         file delete -force $diffile ;# clean useless artifact of diffimage
                #     }
                # }
            }
        }
        
        # report CPU and memory difference in group if it is greater than 10%
        if {$cpu != false || ($image == false && $cpu == false && $memory == false)} {
            if { [expr abs ($gcpu1 - $gcpu2) > 0.5 + 0.005 * abs ($gcpu1 + $gcpu2)] } {
                if {$cpu != false} {
                    _log_and_puts log_cpu "CPU [split $basename /]: [_diff_show_ratio $gcpu1 $gcpu2]" $_dlog_add_info
                } else {
                    _log_and_puts log "CPU [split $basename /]: [_diff_show_ratio $gcpu1 $gcpu2]" $_dlog_add_info
                }
            }
        }
        if {$memory != false || ($image == false && $cpu == false && $memory == false)} {
            if { [expr abs ($gmem1 - $gmem2) > 16 + 0.005 * abs ($gmem1 + $gmem2)] } {
                if {$memory != false} {
                    _log_and_puts log_memory "MEMORY [split $basename /]: [_diff_show_ratio $gmem1 $gmem2]" $_dlog_add_info
                } else {
                    _log_and_puts log "MEMORY [split $basename /]: [_diff_show_ratio $gmem1 $gmem2]" $_dlog_add_info
                }
            }
        }
    }

    if { "$_statvar" == "" } {
        if {$memory != false || ($image == false && $cpu == false && $memory == false)} {
            if {$memory != false} {
                _log_and_puts log_memory "Total MEMORY difference: [_diff_show_ratio $stat(mem1) $stat(mem2)]" $_dlog_add_info
            } else {
                _log_and_puts log "Total MEMORY difference: [_diff_show_ratio $stat(mem1) $stat(mem2)]" $_dlog_add_info
            }
        }
        if {$cpu != false || ($image == false && $cpu == false && $memory == false)} {
            if {$cpu != false} {
                _log_and_puts log_cpu "Total CPU difference: [_diff_show_ratio $stat(cpu1) $stat(cpu2)]" $_dlog_add_info
            } else {
                _log_and_puts log "Total CPU difference: [_diff_show_ratio $stat(cpu1) $stat(cpu2)]" $_dlog_add_info
            }
        }
        if {$image != false || ($image == false && $cpu == false && $memory == false)} {
            if {$image != false} {
                _log_and_puts log_image "Total IMAGE difference: [_diff_show_positive_ratio $stat(img1) $stat(img2)]" $_dlog_add_info
            } else {
                _log_and_puts log "Total IMAGE difference: [_diff_show_positive_ratio $stat(img1) $stat(img2)]" $_dlog_add_info
            }
        }
    }
}

# Auxiliary procedure to save log of results comparison to file
proc _log_html_diff {file log dir1 dir2 highlight_percent} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    # create missing directories as needed
    catch {file mkdir [file dirname $file]}

    # try to open a file
    if [catch {set fd [open $file w]} res] {
        error "Error saving log file $file: $res"
    }
    
    # print header
    puts $fd "<html><head><meta http-equiv='Content-Type' content='text/html; charset=utf-8'/>"
    puts $fd "<title>Diff $dir1 vs. $dir2</title></head><body>"
    puts $fd "<h1>Comparison of test results:</h1>"
    puts $fd "<h2>Version A \[NEW\] - $dir1</h2>"
    puts $fd "<h2>Version B \[REF\] - $dir2</h2>"

    # add script for switching between images on click
    puts $fd ""
    puts $fd "<script type=\"text/javascript\">"
    puts $fd "  function diffimage_toggle(img,url1,url2)"
    puts $fd "  {"
    puts $fd "    if (img.show2nd) { img.src = url1; img.show2nd = false; }"
    puts $fd "    else { img.src = url2; img.show2nd = true; }"
    puts $fd "  }"
    puts $fd "  function diffimage_reset(img,url) { img.src = url; img.show2nd = true; }"
    puts $fd "</script>"
    puts $fd ""

    # print log body
    puts $fd "<pre>"
    set logpath [file split [file normalize $file]]
    foreach line $log {
        # put a line; highlight considerable (> ${highlight_percent}%) deviations of CPU and memory
        if { [regexp "\[\\\[](\[0-9.e+-]+)%\[\]]" $line res value] && 
             [expr abs($value)] > ${highlight_percent} } {
            puts $fd "<table><tr><td bgcolor=\"[expr $value > 0 ? \"ff8080\" : \"lightgreen\"]\">$line</td></tr></table>"
        } elseif { [regexp {^IMAGE[ \t]+([^:]+):[ \t]+([A-Za-z0-9_.-]+) is similar} $line res case img] } {
            if { [catch {eval file join "" [lrange $case 0 end-1]} gridpath] } {
                # note: special handler for the case if test grid directoried are compared directly
                set gridpath ""
            }
            set aCaseName [lindex $case end]
            puts $fd "<table><tr><td bgcolor=\"orange\"><a href=\"[_make_url $file [file join $dir1 $gridpath $aCaseName.html]]\">$line</a></td></tr></table>"
        } elseif { [regexp {^IMAGE[ \t]+([^:]+):[ \t]+([A-Za-z0-9_.-]+)} $line res case img] } {
            # add images
            puts $fd $line
            if { [catch {eval file join "" [lrange $case 0 end-1]} gridpath] } {
                # note: special handler for the case if test grid directoried are compared directly
                set gridpath ""
            }
            set aCaseName [lindex $case end]
            set img1url [_make_url $file [file join $dir1 $gridpath $img]]
            set img2url [_make_url $file [file join $dir2 $gridpath $img]]
            set img1 "<a href=\"[_make_url $file [file join $dir1 $gridpath $aCaseName.html]]\"><img src=\"$img1url\"></a>"
            set img2 "<a href=\"[_make_url $file [file join $dir2 $gridpath $aCaseName.html]]\"><img src=\"$img2url\"></a>"

            set difffile [_diff_img_name $dir1 $dir2 $gridpath $img]
            set imgdurl [_make_url $file $difffile]
            if { [file exists $difffile] } {
                set imgd "<img src=\"$imgdurl\" onmouseout=diffimage_reset(this,\"$imgdurl\") onclick=diffimage_toggle(this,\"$img1url\",\"$img2url\")>"
            } else {
                set imgd "N/A"
            }

            puts $fd "<table><tr><th><abbr title=\"$dir1\">Version A</abbr></th><th><abbr title=\"$dir2\">Version B</abbr></th><th>Diff (click to toggle)</th></tr>"
            puts $fd "<tr><td>$img1</td><td>$img2</td><td>$imgd</td></tr></table>"
        } else {
            puts $fd $line
        }
    }
    puts $fd "</pre></body></html>"

    close $fd
    return
}

# get number of CPUs on the system
proc _get_nb_cpus {} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning
    global tcl_platform env

    if { "$tcl_platform(platform)" == "windows" } {
        # on Windows, take the value of the environment variable 
        if { [info exists env(NUMBER_OF_PROCESSORS)] &&
             ! [catch {expr $env(NUMBER_OF_PROCESSORS) > 0} res] && $res >= 0 } {
            return $env(NUMBER_OF_PROCESSORS)
        }
    } elseif { "$tcl_platform(os)" == "Linux" } {
        # on Linux, take number of logical processors listed in /proc/cpuinfo
        if { [catch {open "/proc/cpuinfo" r} fd] } { 
            return 0 ;# should never happen, but...
        }
        set nb 0
        while { [gets $fd line] >= 0 } {
            if { [regexp {^processor[ \t]*:} $line] } {
                incr nb
            }
        }
        close $fd
        return $nb
    } elseif { "$tcl_platform(os)" == "Darwin" } {
        # on MacOS X, call sysctl command
        if { ! [catch {exec sysctl hw.ncpu} ret] && 
             [regexp {^hw[.]ncpu[ \t]*:[ \t]*([0-9]+)} $ret res nb] } {
            return $nb
        }
    }

    # if cannot get good value, return 0 as default
    return 0
}

# check two files for difference
proc _diff_files {file1 file2} {
    global _dlog_add_info _dlog_add_error _dlog_add_notice _dlog_add_warning

    set fd1 [open $file1 "r"]
    set fd2 [open $file2 "r"]

    set differ f
    while {! $differ} {
        set nb1 [gets $fd1 line1]
        set nb2 [gets $fd2 line2]
        if { $nb1 != $nb2 } { set differ t; break }
        if { $nb1 < 0 } { break }
        if { [string compare $line1 $line2] } {
            set differ t
        }
    }

    close $fd1
    close $fd2

    return $differ
}

# procedure to get name of temporary directory,
# ensuring it is existing and writeable 
proc _get_temp_dir {} {
    global env tcl_platform

    # check typical environment variables 
    foreach var {TempDir Temp Tmp} {
        # check different case
        foreach name [list [string toupper $var] $var [string tolower $var]] {
            if { [info exists env($name)] && [file isdirectory $env($name)] &&
                 [file writable $env($name)] } {
                return [regsub -all {\\} $env($name) /]
            }
        }
    }

    # check platform-specific locations
    set fallback tmp
    if { "$tcl_platform(platform)" == "windows" } {
        set paths "c:/TEMP c:/TMP /TEMP /TMP"
        if { [info exists env(HOMEDRIVE)] && [info exists env(HOMEPATH)] } {
            set fallback [regsub -all {\\} "$env(HOMEDRIVE)$env(HOMEPATH)/tmp" /]
        }
    } else {
        set paths "/tmp /var/tmp /usr/tmp"
        if { [info exists env(HOME)] } {
            set fallback "$env(HOME)/tmp"
        }
    }
    foreach dir $paths {
        if { [file isdirectory $dir] && [file writable $dir] } {
            return $dir
        }
    }

    # fallback case: use subdir /tmp of home or current dir
    file mkdir $fallback
    return $fallback
}

# extract of code from testgrid command used to process jobs running in 
# parallel until number of jobs in the queue becomes equal or less than 
# specified value
proc _testgrid_process_jobs {worker {nb_ok 0}} {
    # bind local vars to variables of the caller procedure
    upvar log log
    upvar logdir logdir
    upvar job_def job_def
    upvar nbpooled nbpooled
    upvar userbreak userbreak
    upvar refresh refresh
    upvar refresh_timer refresh_timer
    upvar index index
    upvar nb_tests nb_tests

    catch {tpool::resume $worker}
    while { ! $userbreak && $nbpooled > $nb_ok } {
        foreach job [tpool::wait $worker [array names job_def]] {
            set job_props $job_def($job)

            notifier-set-message-key "\[$index/$nb_tests\] [lindex $job_props 2]/[lindex $job_props 3]/[lindex $job_props 4]"

            eval _log_test_case \[tpool::get $worker $job\] $job_props log
            unset job_def($job)
            incr nbpooled -1

            incr index

            notifier-step-progress 1
            notifier-process-events
        }

        # check for user break
        if { "[info commands dbreak]" == "dbreak" && [catch dbreak] } {
            set userbreak 1
        }

        # update summary log with requested period
        if { $logdir != "" && $refresh > 0 && [clock_seconds] > $refresh_timer + $refresh } {
            _log_summarize $logdir $log
            set refresh_timer [clock_seconds]
        }
    }
    catch {tpool::suspend $worker}
}

proc _generate_style_css { filepath } {
  set style_fd [open "$filepath" w]
  fconfigure $style_fd -translation lf

  puts $style_fd ":root {"
  puts $style_fd "  --info-color:     rgb(215, 215, 215);"
  puts $style_fd "  --notice-color:   rgb(120, 200, 255);"
  puts $style_fd "  --warning-color:  rgb(250, 170, 70);"
  puts $style_fd "  --error-color:    rgb(255, 120, 120);"

  puts $style_fd "  --case-ok-color:         rgba(85, 112, 5, 1);"
  puts $style_fd "  --case-bad-color:        rgba(154, 86, 3, 1);"
  puts $style_fd "  --case-failed-color:     rgba(156, 27, 27, 1);"
  puts $style_fd "  --case-impovement-color: orange;"
  puts $style_fd "  --case-skipped-color:    rgb(215, 215, 215);"
  puts $style_fd "  --case-ignored-color:    rgb(239, 134, 255);"

  puts $style_fd "  --font-color: #eff0f1;"
  puts $style_fd "  --background-color: #232629;"
  puts $style_fd "}"

  puts $style_fd "html {"
  puts $style_fd "  font-family: source-serif-pro, Georgia, Cambria, \"Times New Roman\", Times, serif;"
  puts $style_fd "  font-size: 12px;"
  puts $style_fd "}"

  puts $style_fd "body {"
  puts $style_fd "  color: var(--font-color);"
  puts $style_fd "  position: relative;"
  puts $style_fd "  background-color: var(--background-color);"
  puts $style_fd "}"

  puts $style_fd "a {"
  puts $style_fd "  color: #447790;"
  puts $style_fd "  text-decoration: none;"
  puts $style_fd "}"

  puts $style_fd "a.cell {"
  puts $style_fd "  color: #ffffffff;"
  puts $style_fd "  text-decoration: none;"
  puts $style_fd "}"

  puts $style_fd "a:hover {"
  puts $style_fd "  color: #FD711F;"
  puts $style_fd "  text-underline-offset: 1pt;"
  puts $style_fd "  text-decoration: underline;"
  puts $style_fd "}"

  puts $style_fd "a.cell:hover {"
  puts $style_fd "  color: #ff995eff;"
  puts $style_fd "  text-underline-offset: 1pt;"
  puts $style_fd "  text-decoration: underline;"
  puts $style_fd "}"

  puts $style_fd "a.cell:visited {"
  puts $style_fd "  color: #ffa8ffff;"
  puts $style_fd "}"

  puts $style_fd "a:visited {"
  puts $style_fd "  color: #ff9e02ff;"
  puts $style_fd "}"

  puts $style_fd "h1, h2, h3 {"
  puts $style_fd "  font-family: 'Sometype Mono', monospace;"
  puts $style_fd "  font-optical-sizing: auto;"
  puts $style_fd "  font-weight: 700;"
  puts $style_fd "  font-style: normal;"
  puts $style_fd "}"

  puts $style_fd "div {"
  puts $style_fd "  background-color: #f1f1f1;"
  puts $style_fd "}"

  puts $style_fd ".screenshot {"
  puts $style_fd "  width: 15%;"
  puts $style_fd "}"

  puts $style_fd ".code-cell {"
  puts $style_fd "  padding-left: 15px;"
  puts $style_fd "  padding-right: 15px;"
  puts $style_fd "  padding-top: 5px;"
  puts $style_fd "  padding-bottom: 5px;"
  puts $style_fd "  border: 0px;"
  puts $style_fd "  font-size: 18px;"
  puts $style_fd "  font-family: Consolas, Monaco, 'Andale Mono', 'Ubuntu Mono', monospace;"
  puts $style_fd "  border-radius: 4px;"
  puts $style_fd "}"

  puts $style_fd ".code {"
  puts $style_fd "  padding: 15px;"
  puts $style_fd "  border: 1px dashed rgba(174, 174, 174, 1);"
  puts $style_fd "  background-color: rgba(36, 36, 36, 1);"
  puts $style_fd "  width: fit-content;"
  puts $style_fd "  font-size: 12px;"
  puts $style_fd "  font-family: Consolas, Monaco, 'Andale Mono', 'Ubuntu Mono', monospace;"
  puts $style_fd "  border-radius: 10px;"
  puts $style_fd "}"

  puts $style_fd ".navigation {"
  puts $style_fd "  padding: 15px;"
  puts $style_fd "  border: 1px solid rgba(113, 113, 113, 1);"
  puts $style_fd "  border-radius: 10px;"
  puts $style_fd "  font-size: 16px;"
  puts $style_fd "  background-color: rgba(36, 36, 36, 1);"
  puts $style_fd "  font-family: Consolas, Monaco, 'Andale Mono', 'Ubuntu Mono', monospace;"
  puts $style_fd "}"

  puts $style_fd ":target {"
  puts $style_fd "  border: 2px solid rgba(171, 0, 177, 1);"
  puts $style_fd "  border-radius: 5px;"
  puts $style_fd "}"

  close $style_fd
}
