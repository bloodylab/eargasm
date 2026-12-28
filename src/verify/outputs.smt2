; Abstract model of activate_profile. Distinct integer IDs denote routes.
; A nonnegative token denotes an entire validated sound profile, 0 neutral
; and -1 absent. Order matters only at capacity, when oldest is evicted.
; This assumes a valid input map and models the exchange, not OS routing.
(set-logic QF_AUFLIA)
(declare-const saved (Array Int Int))
(declare-const current Int)
(declare-const oldTone Int)
(declare-const target Int)
(declare-const oldest Int)
(declare-const other Int)
(declare-const n Int)
(assert (and (<= 0 n) (<= n 128) (>= oldTone 0)))
(assert (and (distinct current target) (= (select saved current) (- 1))))
(define-fun known () Bool (>= (select saved target) 0))
(assert (=> known (> n 0)))
(assert (=> (> n 0) (>= (select saved oldest) 0)))
(define-fun evict () Bool (and (= n 128) (not known)))
(define-fun countAfter () Int (+ n (ite (or known evict) 0 1)))
(define-fun toneAfter () Int (ite known (select saved target) 0))
(define-fun cleared () (Array Int Int)
  (ite evict (store saved oldest (- 1)) (store saved target (- 1))))
(define-fun after () (Array Int Int) (store cleared current oldTone))
; Every exchange stores at least one inactive route and respects the cap.
(push)
(check-sat) ; assumptions
(assert (or (< countAfter 1) (> countAfter 128)))
(check-sat)
(pop)
; A direct switch back retrieves precisely the previous active tone.
(push)
(check-sat) ; assumptions
(assert (distinct (select after current) oldTone))
(check-sat)
(pop)
; The active profile leaves the map. A new route starts neutral.
(push)
(check-sat) ; assumptions
(assert (or (>= (select after target) 0) (and (not known) (distinct toneAfter 0))))
(check-sat)
(pop)
; No unrelated entry changes, except the oldest at capacity on a miss.
(push)
(assert (and (distinct other current target) (or (not evict) (distinct other oldest))))
(check-sat) ; assumptions
(assert (distinct (select after other) (select saved other)))
(check-sat)
(pop)
