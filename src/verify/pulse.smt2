; Ideal real arithmetic for the time step and level follower in dock.blood.
; Pixel output, rounding and the audio callback are outside this model.
(set-logic QF_NRA)
(declare-const dt Real)
(declare-const peak Real)
(declare-const phase Real)
(declare-const level Real)
(declare-const playing Bool)
(declare-const motion Bool)
(declare-const dragging Bool)
(assert (and (<= 0 phase) (< phase 1) (<= 0 level 1)))
(define-fun run () Bool (and playing motion))
(define-fun step () Real (ite run (ite (< dt 0) 0.0 (ite (> dt 0.05) 0.05 dt)) 0.0))
(define-fun sample () Real (ite (< peak 0) 0.0 (ite (> peak 1) 1.0 peak)))
(define-fun total () Real (+ phase (* step 0.52)))
(define-fun next () Real (ite (>= total 1) (- total 1) total))
(define-fun smoothed () Real (+ level (* (- sample level) step 8)))
(define-fun height () Real (ite (or (not motion) dragging) 0.0 (+ 3.4 smoothed)))
; A missed frame advances at most 2.6 percent of a cycle and wraps at most once.
(push)
(check-sat) ; assumptions
(assert (not (and (<= 0 next) (< next 1) (<= 0 (- total phase) 0.026))))
(check-sat)
(pop)
; The level follower stays between the old and new levels without overshoot.
(push)
(check-sat) ; assumptions
(assert (not (and (<= 0 smoothed 1)
                  (ite (< level sample) (<= level smoothed sample) (<= sample smoothed level)))))
(check-sat)
(pop)
; Pause and reduced motion freeze both channels.
(push)
(assert (not run))
(check-sat) ; assumptions
(assert (or (distinct next phase) (distinct smoothed level)))
(check-sat)
(pop)
; A flat line under the pointer, otherwise enough clearance for the stroke.
(push)
(check-sat) ; assumptions
(assert (not (ite (or (not motion) dragging) (= height 0) (and (<= 3.4 height 4.4) (< (+ height 1.5) 8)))))
(check-sat)
(pop)
