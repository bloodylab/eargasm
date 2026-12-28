; Ideal real arithmetic. The renderer rounds each channel to the nearest byte.
(set-logic QF_NRA)
(declare-const t Real)
(declare-const a Real)
(declare-const b Real)
(assert (and (<= 0 t 1) (<= 0 a 255) (<= 0 b 255)))
(define-fun ease ((x Real)) Real (* x x (- 3 (* 2 x))))
(define-fun blend () Real (+ a (* (- b a) (ease t))))
(push)
(check-sat) ; assumptions
(assert (not (and (<= 0 (ease t) 1) (<= 0 blend 255))))
(check-sat)
(pop)
(push)
(assert (and (>= a 170) (>= b 170)))
(check-sat) ; assumptions
(assert (< blend 170))
(check-sat)
(pop)
; The white mix raises weighted luma to 170 before rounding.
(push)
(assert (< a 170))
(define-fun lift () Real (/ (- 170 a) (- 255 a)))
(check-sat) ; assumptions
(assert (not (and (<= 0 lift 1) (= 170 (+ a (* (- 255 a) lift))))))
(check-sat)
(pop)
