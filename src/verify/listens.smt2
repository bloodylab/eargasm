; Model the bounded ListenBrainz FIFO and a single outstanding submission.
; The worker acknowledges only the exact prefix it received. A playing_now
; failure is a separate message and does not change the prefix length.
(set-logic QF_LIA)
(declare-const n Int)
(declare-const sent Int)
(declare-const batch Int)
(declare-const i Int)
(assert (and (<= 0 n) (<= n 500) (<= 1 batch) (<= batch 50)
             (<= 0 sent) (<= sent batch) (<= sent n)))
(define-fun full () Bool (= n 500))
(define-fun appended () Int (ite full n (+ n 1)))
; At capacity, evict the oldest item outside the submitted prefix.
(define-fun newIndex ((k Int)) Int
  (ite (not full) k (ite (< k sent) k (ite (= k sent) (- 1) (- k 1)))))
(push)
(check-sat) ; assumptions
(assert (or (and full (>= sent n)) (> appended 500) (<= appended sent)))
(check-sat)
(pop)
(push)
(check-sat) ; assumptions
(assert (and (<= 0 i) (< i sent) (distinct (newIndex i) i)))
(check-sat)
(pop)
; Acknowledgment removes exactly the submitted prefix after further appends.
(push)
(assert (and (<= sent i) (< i n) (>= (newIndex i) 0)))
(define-fun retained () Int (- (newIndex i) sent))
(check-sat) ; assumptions
(assert (or (< retained 0) (>= retained (- appended sent 1))))
(check-sat)
(pop)
; A failed multi-item request strictly decreases toward an isolated item.
(push)
(assert (> sent 1))
(check-sat) ; assumptions
(assert (or (< (div sent 2) 1) (>= (div sent 2) batch)))
(check-sat)
(pop)
