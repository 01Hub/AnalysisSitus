# Set working variables.
set datafile public/cad/sheet-metal/1393_init.brep

# Number of suppressed blends.
set numSuppressed 19
set expectedTolerance 0.007

# Read input geometry.
set datadir $env(ASI_TEST_DATA)
load-part $datadir/$datafile
fit
#
if { [check-validity] != 1 } {
  error "Initial part is not valid."
}
#
print-summary
#
set initialToler [get-tolerance]

# Kill blends.
if { [kill-blends-inc 1000 -nochecks] != $numSuppressed } {
  error "Unexpected blend suppression result (success expected)."
}

# Check orientations of vertices.
if { [check-vertices-ori] != 1 } {
  error "Some edges have non-distinguishable orientations of vertices."
}

# Check contours of faces.
if { [check-contours] != 1 } {
  error "Some faces have open contours."
}

# Check validity of the result.
if { [check-validity] != 1 } {
  error "Final part is not valid."
}

# Check that tolernace has not significantly degraded.
set finalToler [get-tolerance]
puts "Final tolerance ($finalToler) vs expected tolerance ($expectedTolerance)"
#
if { [expr $finalToler - $expectedTolerance] > 1e-3 } {
  error "Significant tolerance degradation."
}
