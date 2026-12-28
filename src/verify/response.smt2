; Ideal real arithmetic for audio/response.h. Exponential coefficients are
; abstracted as independent convex weights. PCM, rounding and GLSL are tested separately.
(set-logic QF_NRA)
(declare-const sample Real)
(declare-const reference Real)
(declare-const level Real)
(declare-const alpha Real)
(declare-const slow Real)
(assert (and (<= 0 sample 1) (<= 0 reference 1) (<= 0 level 1)
             (<= 0 alpha 1) (<= 0 slow 1)))
(define-fun rise () Real (ite (> sample reference) (- sample reference) 0.0))
(define-fun scale () Real (+ 0.26 (* 1.55 reference)))
(define-fun raw () Real (/ (+ sample (* 0.85 rise)) scale))
(define-fun target () Real (ite (> raw 1) 1.0 raw))
(define-fun update () Real (+ level (* alpha (- target level))))
(define-fun avg () Real (+ reference (* slow (- sample reference))))
(push)
(check-sat) ; assumptions
(assert (not (and (>= scale 0.26) (<= 0 target 1) (<= 0 avg 1) (<= 0 update 1))))
(check-sat)
(pop)
; Ease the rendered level toward the fast envelope without overshooting.
(declare-const previous Real)
(declare-const ease Real)
(assert (and (<= 0 previous 1) (<= 0 ease 1)))
(define-fun output () Real (+ previous (* ease (- update previous))))
(push)
(check-sat) ; assumptions
(assert (not (ite (< previous update) (<= previous output update) (<= update output previous))))
(check-sat)
(pop)
; A band going silent cannot raise the fast envelope or create a transient.
(push)
(assert (= sample 0))
(check-sat) ; assumptions
(assert (or (distinct rise 0) (> update level) (> avg reference)))
(check-sat)
(pop)
(declare-const phase Real)
(declare-const energy Real)
(declare-const drive Real)
(declare-const dt Real)
(assert (and (<= 0 phase) (< phase 6.283185307) (<= 0 dt 0.05)
             (<= 0 energy 8) (<= 0 drive 1)))
(define-fun angle () Real (+ phase (* dt (+ (* 0.7 energy) (* 3.4 drive)))))
(define-fun next () Real (ite (>= angle 6.283185307) (- angle 6.283185307) angle))
(push)
(check-sat) ; assumptions
(assert (not (and (<= 0 next) (< next 6.283185307) (<= 0 (- angle phase) 0.45)
                 (=> (and (= energy 0) (= drive 0)) (= phase next)))))
(check-sat)
(pop)

; Both Tide shaders read the same newest-first history. Model a continuous
; depth in [0,1] and the fraction of a 30 Hz sample since the last shift.
(declare-const depth Real)
(declare-const farther Real)
(declare-const fraction Real)
(declare-const later Real)
(assert (and (<= 0 farther depth 1) (<= 0 fraction later 1)))
(define-fun age ((z Real) (t Real)) Real
  (ite (< (* 31 z) t) 0.0 (- (* 31 z) t)))
(push)
(check-sat) ; assumptions
(assert (not (and (<= 0 (age farther fraction) (age depth fraction) 31)
                  (= (age 0.0 fraction) 0)
                  (<= (age depth later) (age depth fraction))
                  (=> (< fraction later) (=> (> (age depth fraction) 0) (< (age depth later) (age depth fraction)))))))
(check-sat)
(pop)
; An impulse travels toward the camera between history shifts. When a new
; sample arrives, the same impulse moves one slot deeper into the array.
(declare-const slot Real)
(assert (<= 0 slot 30))
(define-fun position ((k Real) (t Real)) Real (/ (+ k t) 31))
(push)
(check-sat) ; assumptions
(assert (not (and (<= 0 (position slot fraction) (position slot later) 1)
                  (= (age (position slot fraction) fraction) slot)
                  (= (position slot 1.0) (position (+ slot 1) 0.0)))))
(check-sat)
(pop)
