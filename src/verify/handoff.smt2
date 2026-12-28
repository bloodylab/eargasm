; The chosen outgoing beat is no later than the cap. The next one lies
; beyond it. Division uses a strictly positive period in milliseconds.
(set-logic QF_NIA)
(declare-const ms Int)
(declare-const period Int)
(declare-const phase Int)
(assert (and (>= ms 0) (<= 300 period 1000) (<= 0 phase ms)))
(define-fun offset () Int (- ms (mod (- ms phase) period)))
(push)
(check-sat) ; assumptions
(assert (or (< offset phase) (> offset ms) (<= (+ offset period) ms)))
(check-sat)
(pop)
; Exclusive ring write end: a producer burst must not touch the retained
; history or any unread sample, even across a wrap.
(declare-const first Int)
(declare-const end Int)
(declare-const read Int)
(declare-const write Int)
(assert (and (<= 0 first) (<= first read) (< read end)
             (<= end write) (< write (+ first 131072))))
(push)
(check-sat) ; assumptions
(assert (= (mod read 131072) (mod write 131072)))
(check-sat)
(pop)
; A gapless join assigns each output sample to exactly one deck.
(declare-const boundary Int)
(declare-const sample Int)
(assert (and (>= boundary 0) (>= sample 0)))
(push)
(check-sat) ; assumptions
(assert (distinct 1 (+ (ite (< sample boundary) 1 0) (ite (>= sample boundary) 1 0))))
(check-sat)
(pop)
