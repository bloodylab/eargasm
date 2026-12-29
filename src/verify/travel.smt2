; Ideal pinhole projection of a fixed terrain point. Height changes driven
; by the audio envelope and projection rounding are outside this model.
(set-logic QF_NRA)
(declare-const dt Real)
(declare-const beat Real)
(declare-const drift Real)
(declare-const near Real)
(declare-const far Real)
(declare-const radius Real)
(assert (and (< 0 dt) (<= dt 0.05) (<= 0 beat 1) (< 0 drift) (<= drift 2)))
(define-fun advance () Real (* dt drift (+ 0.60 (* 0.09 beat))))
(assert (and (>= near 0.55) (> far near) (> radius 0)))
(push)
(check-sat) ; assumptions
(assert (or (<= advance 0) (> advance 0.069) (<= (- near advance) 0)))
(check-sat)
(pop)
; A landmark at a nonzero offset from the vanishing point moves outward.
(define-fun projection ((z Real)) Real (/ radius z))
(define-fun delta ((z Real)) Real (- (projection (- z advance)) (projection z)))
(push)
(check-sat) ; assumptions
(assert (<= (delta near) 0))
(check-sat)
(pop)
; Equal physical offsets show stronger parallax in the foreground.
(push)
(check-sat) ; assumptions
(assert (<= (delta near) (delta far)))
(check-sat)
(pop)
