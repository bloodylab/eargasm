; Ideal real arithmetic for the 25 ms filter ramp and linked output gain.
; This does not model filter coefficients, upstream effects or float rounding.
(set-logic QF_NRA)
(declare-const current Real)
(declare-const target Real)
(declare-const remaining Real)
(assert (and (<= 0.5 current 2) (<= 0.5 target 2) (>= remaining 1)))
(define-fun next () Real (+ current (/ (- target current) remaining)))
(push)
(check-sat) ; assumptions
(assert (not (ite (< current target) (<= current next target) (<= target next current))))
(check-sat)
(pop)
(push)
(assert (= remaining 1))
(check-sat) ; assumptions
(assert (distinct next target))
(check-sat)
(pop)
(declare-const sample Real)
(declare-const peak Real)
(declare-const release Real)
(assert (and (<= (- peak) sample peak) (<= 0 release 1)))
(define-fun gain () Real (ite (and (> peak 1) (> (* peak release) 1)) (/ 1 peak) release))
(push)
(check-sat) ; assumptions
(assert (not (and (<= 0 gain 1) (<= -1 (* sample gain) 1))))
(check-sat)
(pop)
