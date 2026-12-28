; Negated obligations for the integer model in src/core/library.blood.
; Each check must return unsat. n is bounded by the validated library capacity.
(set-logic QF_LIA)
(declare-const n Int)
(declare-const i Int)
(declare-const j Int)
(declare-const src Int)
(declare-const dst Int)
(declare-const mode Int)
(declare-const back Bool)
(declare-const auto Bool)
(define-fun valid ((x Int)) Bool (and (<= 0 x) (< x n)))
(assert (and (<= 0 n) (<= n 50000) (<= 0 mode) (<= mode 2)))
; -1 here represents Option.None.
(define-fun advance ((pos Int)) Int
  (ite (not (valid pos)) (- 1)
    (ite (and auto (= mode 2)) pos
      (ite back
        (ite (> pos 0) (- pos 1) (ite (= mode 1) (- n 1) 0))
        (ite (< (+ pos 1) n) (+ pos 1) (ite (= mode 1) 0 (- 1)))))))
(push)
(check-sat) ; assumptions
(assert (not (or (= (advance i) (- 1)) (valid (advance i)))))
(check-sat)
(pop)
(push)
(check-sat) ; assumptions
(assert (and (= n 0) (not (= (advance i) (- 1)))))
(check-sat)
(pop)
(assert (valid i))
(push)
(check-sat) ; assumptions
(assert (and auto (= mode 2) (not (= (advance i) i))))
(check-sat)
(pop)
(push)
(check-sat) ; assumptions
(assert (and (= mode 1) (not (valid (advance i)))))
(check-sat)
(pop)
(push)
(check-sat) ; assumptions
(assert (and (= mode 0) (not back) (= i (- n 1)) (not (= (advance i) (- 1)))))
(check-sat)
(pop)
(assert (and (valid j) (valid src) (valid dst)))
(define-fun move ((p Int)) Int
  (ite (= p src) dst
    (ite (and (< src p) (<= p dst)) (- p 1)
      (ite (and (<= dst p) (< p src)) (+ p 1) p))))
(push)
(check-sat) ; assumptions
(assert (not (valid (move i))))
(check-sat)
(pop)
(push)
(check-sat) ; assumptions
(assert (and (distinct i j) (= (move i) (move j))))
(check-sat)
(pop)
(push)
(check-sat) ; assumptions
(assert (not (= (move src) dst)))
(check-sat)
(pop)
(push)
(check-sat) ; assumptions
(assert (and (< i j) (distinct src i) (distinct src j) (>= (move i) (move j))))
(check-sat)
(pop)
; Removing a noncurrent item preserves a valid cursor in the shorter queue.
(push)
(assert (distinct src i))
(define-fun after () Int (ite (< src i) (- i 1) i))
(check-sat) ; assumptions
(assert (or (< after 0) (>= after (- n 1))))
(check-sat)
(pop)
; Binary search used by the lyric clock must shrink on either branch.
(push)
(assert (< i j))
(define-fun mid () Int (+ i (div (- j i) 2)))
(check-sat) ; assumptions
(assert (not (and (<= i mid) (< mid j) (< (- mid i) (- j i)) (< (- j (+ 1 mid)) (- j i)))))
(check-sat)
(pop)
; Inserting at any slot including the end preserves the playing occurrence.
(declare-const slot Int)
(assert (and (<= 0 slot) (<= slot n)))
(define-fun shifted ((k Int)) Int (ite (<= slot k) (+ k 1) k))
(push)
(check-sat) ; assumptions
(assert (or (< (shifted i) 0) (> (shifted i) n) (= (shifted i) slot)))
(check-sat)
(pop)
(push)
(check-sat) ; assumptions
(assert (and (< i j) (>= (shifted i) (shifted j))))
(check-sat)
(pop)
; Either endpoint of the selection may be the anchor.
(push)
(define-fun first () Int (ite (< i j) i j))
(define-fun last () Int (ite (< i j) j i))
(check-sat) ; assumptions
(assert (not (and (valid first) (valid last) (<= first last) (<= (+ (- last first) 1) n))))
(check-sat)
(pop)
; Integer milliseconds for the 40 percent transition cap.
(push)
(declare-const length Int)
(declare-const requested Int)
(assert (and (>= length 0) (>= requested 0)))
(define-fun cap () Int (div (* 2 length) 5))
(define-fun duration () Int (ite (<= requested cap) requested cap))
(check-sat) ; assumptions
(assert (or (< duration 0) (> (* 2 duration) length) (> duration requested)))
(check-sat)
(pop)
; Shuffle chooses a positive displacement in 1..n-1 before skipping excluded
; tracks. One subtraction suffices because the sum is strictly below 2*n.
(declare-const delta Int)
(push)
(assert (and (>= n 2) (<= 1 delta) (< delta n)))
(define-fun shifted-index () Int
  (ite (< (+ i delta) n) (+ i delta) (- (+ i delta) n)))
(check-sat) ; assumptions
(assert (or (not (valid shifted-index)) (= shifted-index i)))
(check-sat)
(pop)
; Removing a noncurrent item maps all surviving occurrences in order.
(push)
(assert (and (< i j) (distinct src i) (distinct src j)))
(check-sat) ; assumptions
(assert (>= (ite (< src i) (- i 1) i) (ite (< src j) (- j 1) j)))
(check-sat)
(pop)
; Round trip of a new queue slot, including append.
(push)
(define-fun unshift ((k Int)) Int (ite (> k slot) (- k 1) k))
(check-sat) ; assumptions
(assert (not (= (unshift (shifted i)) i)))
(check-sat)
(pop)
; A valid civil time maps to a unique minute from midnight.
(push)
(declare-const h Int)
(declare-const m Int)
(assert (and (<= 0 h) (< h 24) (<= 0 m) (< m 60)))
(define-fun minute () Int (+ (* h 60) m))
(check-sat) ; assumptions
(assert (or (< minute 0) (>= minute 1440)
            (distinct (div minute 60) h) (distinct (mod minute 60) m)))
(check-sat)
(pop)
