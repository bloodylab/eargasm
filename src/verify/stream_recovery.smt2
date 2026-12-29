; stream_recovery.blood. A recovery chain begins with the original queue
; length on automatic advance. New queue entries cannot increase its budget.
(set-logic QF_UFLIA)
(declare-const initial Int)
(declare-const remaining Int)
(declare-const n Int)
(declare-const cursor Int)
(declare-const playing Bool)
(declare-const automatic Bool)
(assert (and (<= 0 remaining initial 50000) (<= 1 n 50000) (<= 0 cursor) (< cursor n)))
(assert (=> (not automatic) (= remaining 0)))
(define-fun search () Bool (and playing (> remaining 1)))
(define-fun left () Int (ite search (- remaining 1) 0))
; Every continuing chain consumes at least one of the original attempts.
(push)
(assert search)
(check-sat) ; assumptions
(assert (not (and (<= 1 left) (< left remaining) (< left initial))))
(check-sat)
(pop)

; A single iteration of advance(n,pos,mode,false,false). A shuffle draw can
; choose any in-range starting point. Repeat-one uses the same forward step.
(declare-const pos Int)
(declare-const mode Int)
(declare-const shuffle Bool)
(declare-fun path (Int) Int)
(declare-fun failed (Int) Bool)
(declare-fun blocked (Int) Bool)
(declare-fun missing (Int) Bool)
(assert (and (<= 0 pos) (< pos n) (<= 0 mode 2)))
(define-fun wrap () Bool (or shuffle (= mode 1)))
(define-fun next () Int (ite (< (+ pos 1) n) (+ pos 1) (ite wrap 0 (- 1))))
(define-fun tried ((id Int)) Bool (or (failed id) (= id (path cursor))))
(define-fun selected () Bool (and search (>= next 0) (not (blocked next))
                                 (not (missing next)) (not (tried (path next)))))
(push)
(assert (and selected (= pos cursor) (= pos (- n 1)) (= mode 1) (not shuffle) (= next 0)))
(check-sat) ; example
(pop)
(push)
(check-sat) ; assumptions
(assert (and selected (or (not automatic) (not playing) (= remaining 1))))
(check-sat)
(pop)
(push)
(assert selected)
(check-sat) ; assumptions
(assert (or (>= next n) (= next cursor) (= (path next) (path cursor))
            (failed (path next)) (and (not wrap) (<= next pos))))
(check-sat)
(pop)
