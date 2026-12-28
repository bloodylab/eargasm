; Catalog header, song rows and request cancellation in logical units.
(set-logic QF_LIA)
(declare-const w Int)
(assert (>= w 474))
(declare-const matches Bool)
(define-fun open () Int (- w 74))
(define-fun play () Int (- w 208))
(declare-const paged Bool)
(define-fun reserve () Int (ite matches 260 126))
(define-fun more () Int (- w reserve 36))
(define-fun title-end () Int (- w reserve (ite paged 82 0)))
(push)
; Preserve six points around More, or twelve after an unpaged title.
(check-sat) ; assumptions
(assert (or (<= title-end 0)
            (and paged (or (> (+ title-end 6) more)
                           (> (+ more 76 6) (ite matches play open))))
            (and (not paged) (> (+ title-end 12) (ite matches play open)))
            (> (+ play 128 6) open)
            (> (+ open 70 4) w)))
(check-sat)
(pop)
(push)
; Matched art, title and actions stay inside the row without overlap.
(define-fun local-play () Int (- w 174))
(define-fun song-end () Int (+ 54 (- w 238)))
(check-sat) ; assumptions
(assert (or (> (+ 6 42 6) 54)
            (<= song-end 54)
            (> (+ song-end 10) local-play)
            (> (+ local-play 94 6) open)))
(check-sat)
(pop)
; Each Back or retry increments the active ticket. A late response with
; any older ticket cannot pass receive_lookup's equality test.
(declare-const pending Int)
(declare-const prior Int)
(declare-const retries Int)
(assert (and (>= prior 0) (>= pending prior) (>= retries 0)))
(push)
(check-sat) ; assumptions
(assert (= prior (+ pending 1 retries)))
(check-sat)
(pop)
