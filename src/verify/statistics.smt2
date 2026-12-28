; UTC day age and bucket order on the three supported listening timelines.
(set-logic QF_LIA)
(declare-const age Int)
(declare-const older Int)
(declare-const span Int)
(assert (or (= span 7) (= span 30) (= span 365)))
(assert (and (<= 0 age) (< age span)))
(define-fun bucket ((a Int)) Int (ite (= span 365) (- 11 (div (* 12 a) 365)) (- span 1 a)))
(push)
(check-sat) ; assumptions
(assert (or (< (bucket age) 0) (>= (bucket age) (ite (= span 365) 12 span))))
(check-sat)
(pop)
(push)
(check-sat) ; assumptions
(assert (and (< age older) (< older span) (> (bucket older) (bucket age))))
(check-sat)
(pop)
(push)
(check-sat) ; assumptions
(assert (or (distinct (bucket (- span 1)) 0) (distinct (bucket 0) (ite (= span 365) 11 (- span 1)))))
(check-sat)
(pop)
