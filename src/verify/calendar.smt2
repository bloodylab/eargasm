; Monday-first UTC history. Each age identifies a unique visible cell.
(set-logic QF_LIA)
(declare-const today Int)
(declare-const age Int)
(assert (and (>= today 1) (<= 0 age) (< age 365) (< age today)))
(define-fun slot () Int (- (+ 364 (mod (+ (mod today 7) 3) 7)) age))
(define-fun col () Int (div slot 7))
(define-fun row () Int (mod slot 7))
(push)
(check-sat) ; assumptions
(assert (or (< col 0) (>= col 53) (distinct row (mod (+ (- today age) 3) 7))
            (> (+ 145 (* row 12) 12) 234)))
(check-sat)
(pop)
; A column is at least three pixels wide. Bound the edge multiplication
; and prove neighboring edges stay ordered using the division remainder.
(declare-const width Int)
(declare-const product Int)
(assert (and (<= 159 width) (<= width 32768) (<= 0 product) (<= product (* 52 width))))
(define-fun left () Int (div product 53))
(define-fun right () Int (div (+ product width) 53))
(push)
(check-sat) ; assumptions
(assert (or (> (+ product width) 2147483647) (< left 0) (> right width) (< (- right left) 3)))
(check-sat)
(pop)
