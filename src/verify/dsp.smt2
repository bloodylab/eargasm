; rhythm.blood normalization_gain after measurement. Ideal real dB inputs,
; no logarithm, floating-point rounding, gain application or clipping model.
(set-logic QF_LIRA)
(declare-const level Real)
(declare-const peak Real)
(declare-const louderLevel Real)
(declare-const louderPeak Real)
(declare-const trial Int)
(assert (and (>= louderLevel level) (>= louderPeak peak)))
(define-fun gain ((l Real) (p Real)) Int
  (let ((target (- (- 18.0) l)) (margin (- (- 3.0) p)))
    (let ((db (ite (< target margin) target margin)))
      (to_int (ite (< db (- 30.0)) (- 30.0) (ite (> db 6.0) 6.0 db))))))
(define-fun g () Int (gain level peak))
(define-fun safe ((x Int)) Bool
  (and (<= (+ level (to_real x)) (- 18.0)) (<= (+ peak (to_real x)) (- 3.0))))
; Witness a fractional, peak-limited cut with a feasible alternative.
(push)
(assert (and (= level (- 24.0)) (= peak (- 0.25)) (= g (- 3)) (safe trial) (< (- 30) trial g)))
(check-sat) ; example
(pop)
; Absolute gain limits.
(push)
(check-sat) ; assumptions
(assert (not (<= (- 30) g 6)))
(check-sat)
(pop)
; A ceiling is missed exactly when even maximum attenuation is insufficient.
(push)
(check-sat) ; assumptions
(assert (distinct (safe g) (and (<= level 12.0) (<= peak 27.0))))
(check-sat)
(pop)
; No higher whole-dB setting within the controls satisfies both ceilings.
(push)
(check-sat) ; assumptions
(assert (and (<= (- 30) trial 6) (safe trial) (> trial g)))
(check-sat)
(pop)
; Raising either measurement cannot increase applied gain.
(push)
(check-sat) ; assumptions
(assert (> (gain louderLevel louderPeak) g))
(check-sat)
(pop)
; Below the boost cap and above the cut floor, at least one ceiling
; has less than one dB of unused headroom.
(push)
(check-sat) ; assumptions
(assert (and (< (- 30) g 6) (<= (+ level (to_real g)) (- 19.0))
             (<= (+ peak (to_real g)) (- 4.0))))
(check-sat)
(pop)
