; Settings and scrolling geometry in logical points. Positive dimensions
; and nonnegative dividends make integer div agree with Blood truncation.
(set-logic QF_LIA)
(declare-const width Int)
(declare-const height Int)
(assert (and (<= 840 width 16384) (<= 590 height 16384)))
(define-fun bottom () Int (- height 102))
(define-fun rail-bottom () Int height)

; Settings hides the side panel. options.settings -> calibration_panel
; takes seven points on each side, then nine more for the six-band strip.
(push)
(define-fun rail () Int (ite (< width 1050) 78 196))
(define-fun area () Int (- width rail 52))
(define-fun inner () Int (- area 14 18))
(define-fun span () Int (- inner 2))
; Expand the six cumulative cuts so all products stay linear.
(define-fun cut ((i Int)) Int
  (div (ite (= i 0) 0 (ite (= i 1) span (ite (= i 2) (* 2 span)
       (ite (= i 3) (* 3 span) (ite (= i 4) (* 4 span)
       (ite (= i 5) (* 5 span) (* 6 span))))))) 6))
(define-fun left ((i Int)) Int (+ 3 (cut i)))
(define-fun cell ((i Int)) Int (- (cut (+ i 1)) (cut i) 4))
(declare-const band Int)
(assert (<= 0 band 5))
; Witness for desktop settings.
(check-sat) ; example
; Heading clears the tab panel by nine points and the first button by twelve.
(push)
(check-sat) ; assumptions
(assert (not (and (>= (- area 555) 155)
                  (= (- (- area 546) (- area 555)) 9)
                  (= (+ 3 114 4 160 4 123 4 131 3) 546)
                  (<= (+ 136 344 8) bottom))))
(check-sat)
(pop)
; Each calibration button is at least 108 points wide and rounding
; distributes the remainder by at most one point per button.
(push)
(check-sat) ; assumptions
(assert (not (and (>= (cell band) 108)
                  (<= (- (div span 6) 4) (cell band) (- (div span 6) 3)))))
(check-sat)
(pop)
; Half-open hit boxes leave three points at both ends and four between.
(push)
(check-sat) ; assumptions
(assert (not (and (= (left 0) 3) (= (+ (left 5) (cell 5)) (- inner 3))
                  (=> (< band 5) (= (+ (left band) (cell band) 4) (left (+ band 1)))))))
(check-sat)
(pop)
(pop)

; Playlist rail. Compare rail_limit with the independent paint break
; y + 34 > bottom - 65 in library.rail.
(push)
(declare-const entries Int)
(assert (<= 0 entries 50000))
(define-fun slots () Int (div (+ (- rail-bottom 65 375) 2) 36))
(define-fun limit () Int (ite (> entries slots) (- entries slots) 0))
(define-fun fits ((rank Int)) Bool (<= (+ 375 (* rank 36) 34) (- rail-bottom 65)))
; Witness for rail scrolling.
(check-sat) ; example
; The minimum desktop height makes max(1, slots) redundant.
(push)
(check-sat) ; assumptions
(assert (not (and (>= slots 1) (fits (- slots 1)) (not (fits slots)))))
(check-sat)
(pop)
; The last entry is reachable and no smaller offset can reveal it.
(push)
(assert (> entries 0))
(check-sat) ; assumptions
(assert (not (and (<= 0 limit (- entries 1)) (fits (- entries limit 1))
                  (=> (> limit 0) (not (fits (- entries limit)))))))
(check-sat)
(pop)
; Empty and short lists have no scroll, long lists end on a full page.
(push)
(check-sat) ; assumptions
(assert (not (and (= (= limit 0) (<= entries slots))
                  (=> (> limit 0) (= (- entries limit) slots)))))
(check-sat)
(pop)
(pop)

; Filtered market picker, including stale focus after filtering.
(push)
(declare-const count Int)
(declare-const rank Int)
(assert (<= 0 count 68))
(define-fun focus () Int (ite (or (= count 0) (< rank 0)) 0 (ite (< rank count) rank (- count 1))))
(define-fun capacity () Int (div (- height 194) 38))
(define-fun visible () Int (ite (< capacity 13) capacity 13))
(define-fun last () Int (ite (> count visible) (- count visible) 0))
(define-fun centered () Int (- focus (div visible 2)))
(define-fun first () Int (ite (< centered 0) 0 (ite (> centered last) last centered)))
(define-fun end () Int (ite (< (+ first visible) count) (+ first visible) count))
; Witness for country selection.
(check-sat) ; example
; The dialog clears both window edges and uses every available full row up to the cap.
(push)
(check-sat) ; assumptions
(assert (not (and (<= 10 visible 13) (<= (+ 146 (* visible 38) 48) height)
                  (=> (< visible 13) (> (+ 194 (* (+ visible 1) 38)) height)))))
(check-sat)
(pop)
; No phantom rows even for an empty filter result. Focus stays on screen.
(push)
(check-sat) ; assumptions
(assert (not (and (<= 0 first end count) (= (- end first) (ite (< count visible) count visible))
                  (=> (> count 0) (and (<= first focus) (< focus end))))))
(check-sat)
(pop)
; Advancing focus by one moves the viewport by at most one, never backwards.
(push)
(assert (< 0 count))
(assert (< (+ focus 1) count))
(define-fun next () Int (ite (< (+ centered 1) 0) 0 (ite (> (+ centered 1) last) last (+ centered 1))))
(check-sat) ; assumptions
(assert (not (<= first next (+ first 1))))
(check-sat)
(pop)
(pop)

; Vertical calibration geometry, matching calibration_rows and its panel inset.
(push)
(define-fun bands () Int (+ 136 3 55))
(define-fun readouts () Int (+ bands 42 8))
(define-fun card () Int (+ readouts 20 8))
(define-fun compare () Int (+ card 140 8))
(check-sat) ; assumptions
(assert (not (and (= (- readouts (+ bands 42)) (- card (+ readouts 20)) 8)
                  (<= (+ compare 46 12) (+ 136 344)) (<= (+ 136 344 8) bottom))))
(check-sat)
(pop)

; Back precedes Search or the centered tabs by eight points. Keep the
; stage group clear of the native buttons (rightmost edge 83) and picker.
(push)
(define-fun nav-x () Int (+ (ite (< width 1050) 78 196) 24))
(define-fun right () Int (- width (ite (< width 1140) 236 280) 28))
(define-fun available () Int (- right nav-x 48 148))
(define-fun tabs () Int (- (div width 2) 150))
(define-fun stage-back () Int (- tabs 48))
(define-fun field () Int (ite (> available 460) 460 available))
(check-sat) ; assumptions
(assert (not (and (>= field 260)
                  (<= (+ nav-x 48 field 14) (- right 134))
                  (<= (+ 83 8) stage-back)
                  (= (+ stage-back 40 8) tabs)
                  (<= (+ tabs 300 8) (- width 160)))))
(check-sat)
(pop)

; A 32-point close target in a header with a 24-point hover disc.
; For Queue, the next action starts 15 points above its center at 52.
(push)
(declare-const inset Int)
(declare-const header-y Int)
(assert (and (<= 20 inset 37) (<= (- 2147483648) header-y (- height 74))))
(define-fun close-x () Int (- width inset 16))
(define-fun close-y () Int (+ header-y inset (- 16)))
(check-sat) ; assumptions
(assert (not (and (= (- width close-x 32) (- close-y header-y))
                  (>= (- close-y header-y) 4)
                  (<= (+ close-y 32 4) (+ header-y (* 2 inset)))
                  (=> (= inset 20) (< (+ close-y 32) (- (+ header-y 52) 15))))))
(check-sat)
(pop)

; The ninth keycap still clears the dock after reserving an eight-point gap.
(push)
(define-fun space () Int (div (- height 268) 9))
(define-fun step () Int (ite (> space 45) 45 space))
(check-sat) ; assumptions
(assert (or (< (- step 8) 27) (> (+ 164 (* 9 step)) bottom)))
(check-sat)
(pop)

; Before input routing, clamp a saved local or remote table offset to the
; current viewport. A nonempty table must still paint at least one row.
(push)
(declare-const rows Int)
(declare-const saved Int)
(declare-const origin Int)
(assert (and (<= 0 rows 50000) (<= 0 saved 2147483647) (<= 200 origin 440)))
(define-fun extent () Int (* 62 rows))
(define-fun viewport () Int (- bottom origin))
(define-fun maximum () Int (ite (> extent viewport) (- extent viewport) 0))
(define-fun offset () Int (ite (> saved maximum) maximum saved))
(check-sat) ; assumptions
(assert (not (and (<= 0 offset saved)
                  (=> (<= saved maximum) (= offset saved))
                  (=> (<= extent viewport) (= offset 0))
                  (=> (> rows 0) (< (div offset 62) rows))
                  (=> (> saved maximum) (>= (+ offset viewport) extent)))))
(check-sat)
(pop)
