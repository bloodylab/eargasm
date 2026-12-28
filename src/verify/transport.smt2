; transition.blood blend_ms, in source milliseconds. Edge offsets come from
; the two 12-second analysis windows. No device-clock or float conversion.
(set-logic QF_NIA)
(define-fun minimum ((a Int) (b Int)) Int (ite (< a b) a b))
(declare-const limit Int)
(declare-const fallback Int)
(declare-const leftReady Bool)
(declare-const rightReady Bool)
(declare-const beats Bool)
(declare-const p Int)
(declare-const q Int)
(declare-const lc Int)
(declare-const rc Int)
(declare-const lastBeat Int)
(declare-const firstBeat Int)
(declare-const le Int)
(declare-const re Int)
(declare-const k Int)
(assert (and (>= limit 0) (>= fallback 0) (>= p 0) (>= q 0)
             (<= 0 lc 100) (<= 0 rc 100) (>= le 0) (>= re 0)
             (<= 0 lastBeat 12000) (<= 0 firstBeat 12000) (>= k 0)))
(define-fun ready () Bool (and leftReady rightReady))
(define-fun diff () Int (ite (> p q) (- p q) (- q p)))
(define-fun grid () Bool (and beats (>= lc 50) (>= rc 50)
                             (<= 300 p 1000) (<= diff (div p 20))))
(define-fun phase () Int (+ lastBeat firstBeat))
(define-fun cap () Int (minimum limit (* 8 p)))
(define-fun fits () Bool (and ready grid (<= phase cap)))
(define-fun steps () Int (ite fits (div (- cap phase) p) 0))
(define-fun span () Int (+ phase (* steps p)))
(define-fun aligned () Bool (and fits (>= span (* 2 p))))
(define-fun energy () Int (ite (> le re) le re))
(define-fun adaptive () Int (ite (< energy 55) 5000 (ite (< energy 130) 3000 1200)))
(define-fun result () Int (ite (not ready) (minimum limit fallback)
                               (ite aligned span (minimum limit adaptive))))
; Witness a real alignment with a nonzero phase and a rounded-down cap.
(push)
(assert (and aligned (> phase 0) (> steps 0) (< span cap)))
(check-sat) ; example
(pop)
; Every branch respects the source budget.
(push)
(check-sat) ; assumptions
(assert (not (<= 0 result limit)))
(check-sat)
(pop)
; Integer tolerance admits exactly the inclusive five-percent band.
(push)
(check-sat) ; assumptions
(assert (distinct grid (and beats (>= lc 50) (>= rc 50) (<= 300 p 1000)
                            (<= (* 19 p) (* 20 q) (* 21 p)))))
(check-sat)
(pop)
; Aligned overlap hits both transients and lasts two to eight periods.
(push)
(check-sat) ; assumptions
(assert (and aligned (not (and (<= (* 2 p) result (* 8 p))
                               (<= 0 steps 8) (= (- result firstBeat) (+ lastBeat (* steps p)))))))
(check-sat)
(pop)
; No eligible beat is missed, including when phase itself is a valid span.
(push)
(define-fun candidate () Int (+ phase (* k p)))
(check-sat) ; assumptions
(assert (and ready grid (<= (* 2 p) candidate limit) (<= candidate (* 8 p))
             (or (not aligned) (> candidate result))))
(check-sat)
(pop)
; Missing analysis bypasses both grid and energy policy.
(push)
(check-sat) ; assumptions
(assert (and (or (not leftReady) (not rightReady))
             (not (and (<= result fallback) (or (= result limit) (= result fallback))))))
(check-sat)
(pop)
; Either loud edge forces the shortest adaptive tier. Both must be quiet
; for the longest tier. Check the middle tier independently of max().
(push)
(check-sat) ; assumptions
(assert (and ready (not aligned)
             (distinct result (minimum limit
               (ite (or (>= le 130) (>= re 130)) 1200
                 (ite (or (>= le 55) (>= re 55)) 3000 5000))))))
(check-sat)
(pop)
