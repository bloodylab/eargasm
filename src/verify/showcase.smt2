; Discover content width with the queue open at 840 or wider.
(set-logic QF_LIA)
(declare-const w Int)
(assert (<= 474 w 16384))
(define-fun lead () Int (ite (< w 522) 174 (ite (> w 750) 250 (div w 3))))
(define-fun span () Int (- w lead 12))
(define-fun step () Int (div (+ lead 12) 2))
(define-fun narrow () Int (ite (>= span 456) (- (div (+ span 12) 2) 12) span))
; Two small rows fit the lead square with at least 74px of text after art and padding.
(push)
(check-sat) ; assumptions
(assert (or (> (- (* 2 step) 12) lead) (< (- narrow (- step 12) 20) 74)))
(check-sat)
(pop)
(declare-const start Int)
(declare-const end Int)
(declare-const scroll Int)
(assert (and (<= 0 start end) (>= scroll 0)))
(define-fun top () Int (ite (< (- end scroll) start) start (- end scroll)))
(define-fun offset () Int (ite (> scroll (- end start)) (- scroll (- end start)) 0))
; Rows remain continuous when headings pin.
(push)
(check-sat) ; assumptions
(assert (or (< top start) (< offset 0) (distinct (- top offset) (- end scroll))))
(check-sat)
(pop)
(declare-const count Int)
(declare-const bottom Int)
(assert (and (<= 1 count 50000) (>= bottom (+ start 136))))
(define-fun limit () Int (- (+ end 74 (* 62 count)) bottom))
(assert (= scroll (ite (> limit 0) limit 0)))
; The last row is unobstructed at the end of the document.
(push)
(check-sat) ; assumptions
(assert (or (> (+ top 74 (* 62 count) (- offset)) bottom) (> offset (* 62 (- count 1)))))
(check-sat)
(pop)
