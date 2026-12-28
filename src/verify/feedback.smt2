; Ideal arithmetic for the heart in ui/feedback.blood and control easing
; in host/feedback.h. Shader samples and floating-point rounding are separate.
(set-logic QF_NRA)
(declare-const t Real)
(declare-const liked Bool)
(declare-const hover Real)
(declare-const press Real)
(assert (and (<= 0 t 1) (<= 0 hover 1) (<= 0 press 1)))
(define-fun ease ((u Real)) Real (* u u (- 3 (* 2 u))))
(define-fun up () Real
  (ite (< t 0.15) (- 1 (* 0.1 (ease (/ t 0.15))))
    (ite (< t 0.44) (+ 0.9 (* 0.29 (ease (/ (- t 0.15) 0.29))))
      (- 1.19 (* 0.19 (ease (/ (- t 0.44) 0.56)))))))
(define-fun down () Real
  (ite (< t 0.38) (- 1 (* 0.13 (ease (/ t 0.38))))
    (+ 0.87 (* 0.13 (ease (/ (- t 0.38) 0.62))))))
(define-fun size () Real (ite liked up down))
(define-fun zoom () Real (+ size (* t (- (* 0.055 hover) (* 0.145 press)))))
; The transport glyph changes at the minimum of its scale curve.
(define-fun glyph () Real
  (ite (< t 0.32) (- 1 (* 0.42 (ease (/ t 0.32))))
    (ite (< t 0.74) (+ 0.58 (* 0.5 (ease (/ (- t 0.32) 0.42))))
      (- 1.08 (* 0.08 (ease (/ (- t 0.74) 0.26)))))))
; Press depth and hover growth cannot invert the glyph or escape its margin.
(push)
(check-sat) ; assumptions
(assert (not (and (<= 0.87 size 1.19) (<= 0.725 zoom 1.245) (<= 0.58 glyph 1.08))))
(check-sat)
(pop)
; The animated glyph meets the static scale at both endpoints.
(push)
(assert (or (= t 0) (= t 1)))
(check-sat) ; assumptions
(assert (or (distinct size 1) (distinct glyph 1)))
(check-sat)
(pop)
; In ideal fractions, expanding around any volume keeps its thumb on
; the rail and both rail ends inside the reserved pointer region.
(declare-const filled Real)
(assert (<= 0 filled 1))
(define-fun trim () Real (* 0.32 (- 1 (ease t))))
(define-fun left () Real (* trim filled))
(define-fun right () Real (+ left (- 1 trim)))
; Reversing a hover from any intermediate value remains between the
; previous level and its new target.
(declare-const target Bool)
(define-fun level () Real (+ hover (* (- (ite target 1.0 0.0) hover) (ease t))))
(push)
(check-sat) ; assumptions
(assert (not (and (ite target (<= hover level 1) (<= 0 level hover))
                  (<= 0 left filled right 1))))
(check-sat)
(pop)
; No pulse can outlive its own time window or leak to another track.
(declare-const enabled Bool)
(declare-const same Bool)
(declare-const elapsed Real)
(define-fun duration () Real (ite liked 0.36 0.22))
(define-fun phase () Real (ite (and same enabled (< elapsed duration))
  (ite (< elapsed 0) 0.0 (/ elapsed duration)) 1.0))
(push)
(check-sat) ; assumptions
(assert (or (not (<= 0 phase 1)) (and (< phase 1) (or (not enabled) (not same) (>= elapsed duration)))))
(check-sat)
(pop)
