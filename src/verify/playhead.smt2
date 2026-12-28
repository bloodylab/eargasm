; Ideal real arithmetic for the display-only clock in core/playhead.blood.
; A source position and a display position are measured in seconds.
(set-logic QF_NRA)
(declare-const rate Real)
(declare-const sample Real)
(declare-const last Real)
(declare-const dt Real)
(declare-const valid Bool)
(assert (and (<= 0.5 rate 2) (>= sample 0) (>= last 0)))
(define-fun step () Real (* dt rate))
(define-fun predicted () Real (+ last step))
(define-fun error () Real (- sample predicted))
(define-fun threshold () Real (* 0.1 rate))
(define-fun reset () Bool (or (not valid) (< dt 0) (> dt 0.1)
                             (> error threshold) (< error (- threshold))))
(define-fun clamp ((x Real) (lo Real) (hi Real)) Real (ite (< x lo) lo (ite (> x hi) hi x)))
(define-fun band () Real (* 0.08 step))
(define-fun correction () Real (clamp (* error dt 5) (- band) band))
(define-fun estimated () Real (+ predicted correction))
(define-fun limit () Real (+ sample (* 0.04 rate)))
(define-fun next () Real (ite reset sample (ite (> estimated limit) limit estimated)))
; Leads are bounded even during stalls or discontinuities.
(push)
(check-sat) ; assumptions
(assert (not (<= 0 next limit)))
(check-sat)
(pop)
; A seek or late frame immediately takes the authoritative sample.
(push)
(assert reset)
(check-sat) ; assumptions
(assert (distinct next sample))
(check-sat)
(pop)
; During continuous playback with an unchanged rate the sample cannot
; regress, so the prior display position is within the current lead limit.
(push)
(assert (and (not reset) (<= last limit)))
(check-sat) ; assumptions
(assert (or (< next last) (> next (+ last (* 1.08 step)))))
(check-sat)
(pop)
; Away from the stall limit, every tick advances at least 92% of its step.
(push)
(assert (and (not reset) (> dt 0) (<= estimated limit)))
(check-sat) ; assumptions
(assert (or (<= next last) (< next (+ last (* 0.92 step)))))
(check-sat)
(pop)
