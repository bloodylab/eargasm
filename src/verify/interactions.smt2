; library_table and sidebar use half-open hover rectangles. Model the
; vertical coordinate relative to the first unclipped viewport pixel.
(set-logic QF_LIA)
(declare-const height Int)
(declare-const scroll Int)
(declare-const n Int)
(declare-const i Int)
(declare-const py Int)
(declare-const pressed Bool)
(declare-const released Bool)
(declare-const context Bool)
(declare-const right Int)
(assert (and (<= 590 height 16384) (<= 1 n 50000) (<= 0 i) (< i n)
             (<= 0 scroll 3200000) (<= 1 right 16384)))

; Track table continues beneath the glass to the bottom of the window.
(push)
(declare-const top Int)
(declare-const glass Bool)
(assert (<= 200 top 440))
(define-fun bottom () Int (- height 102))
(define-fun viewport () Int (- bottom top))
(define-fun paint () Int (- (ite glass height bottom) top))
(define-fun first () Int (div scroll 62))
(define-fun limit () Int (+ first 2 (div paint 62)))
(define-fun end () Int (ite (< n limit) n limit))
(define-fun y () Int (- (* i 62) scroll))
(define-fun hot () Bool (and (<= 0 py) (< py viewport) (<= y py) (< py (+ y 60))))
(declare-const sameSource Bool)
; rows.row_pointer and track_pointer. Distinct actions, payloads tested in Blood.
(define-fun action () Int
  (ite (and (not context) pressed (< 49 right) (<= right 90)) 1
  (ite (or context (and pressed (<= right 49))) 2
  (ite (and released (or pressed sameSource)) 3 (ite pressed 4 0)))))
; Witness for a hit on a painted track.
(push)
(assert hot)
(check-sat) ; example
(pop)
; Every row intersecting the paint clip is visited, including partial rows.
(push)
(assert (and (< y paint) (> (+ y 60) 0)))
(check-sat) ; assumptions
(assert (not (and (=> glass (>= (+ top paint) (+ bottom 94))) (<= first i) (< i end) (<= end n))))
(check-sat)
(pop)
; A hit identifies one row and cannot occur in the gutter or under glass.
(push)
(check-sat) ; assumptions
(assert (not (= hot (and (<= 0 py) (< py viewport)
                         (= i (div (+ py scroll) 62)) (< (mod (+ py scroll) 62) 60)))))
(check-sat)
(pop)
; Context wins over both buttons. A primary press owns exactly one target.
(push)
(check-sat) ; assumptions
(assert (not (and (=> context (= action 2))
                  (=> (and pressed (not context))
                      (= action (ite (<= right 49) 2 (ite (<= right 90) 1 (ite released 3 4))))))))
(check-sat)
(pop)
; Only a quick body tap or a matching release can play. Dragging across
; rows and releasing cannot start a second occurrence of the same track.
(push)
(check-sat) ; assumptions
(assert (not (= (= action 3) (and (not context) released
                                   (ite pressed (> right 90) sameSource)))))
(check-sat)
(pop)
(pop)

; Queue sidebar. The remove target excludes the active occurrence.
(push)
(declare-const mac Bool)
(declare-const active Bool)
(declare-const stage Bool)
(define-fun bottom () Int (ite stage (- height 78) height))
(assert (<= 7 right (ite stage 534 274)))
(define-fun top () Int (+ (ite mac 8 18) 20 62 (ite stage 24 0)))
(define-fun viewport () Int (- bottom top 20))
(define-fun first () Int (ite (< scroll 64) 0 (- (div scroll 64) 1)))
(define-fun limit () Int (+ first (div bottom 64) 3))
(define-fun end () Int (ite (< n limit) n limit))
(define-fun y () Int (- (* i 64) scroll))
(define-fun hot () Bool (and (<= 0 py) (< py viewport) (<= y py) (< py (+ y 62))))
(define-fun grip () Bool (<= right 42))
(define-fun remove () Bool (and (> right 42) (<= right 74) (not active)))
; 0 idle, 1 menu, 2 remove, 3 select, 4 handle drag, 5 body drag.
(define-fun action () Int
  (ite context 1 (ite (not pressed) 0 (ite remove 2 (ite released
      (ite grip 0 3) (ite grip 4 5))))))
; Witness for a hit on a painted queue row.
(push)
(assert hot)
(check-sat) ; example
(pop)
; Every visible queue row is visited, even during a one-slot displacement.
(push)
(declare-const shift Int)
(assert (and (<= -64 shift 64) (< (+ y shift) viewport) (> (+ y shift 62) 0)))
(check-sat) ; assumptions
(assert (not (and (<= first i) (< i end) (<= end n))))
(check-sat)
(pop)
; Insertion from a library drag and the row hover identify the same index.
(push)
(define-fun raw () Int (div (+ py scroll) 64))
(check-sat) ; assumptions
(assert (not (= hot (and (<= 0 py) (< py viewport)
                         (= i (ite (< raw n) raw n)) (< (mod (+ py scroll) 64) 62)))))
(check-sat)
(pop)
; A right click always opens the menu. The active row and grip are protected.
(push)
(check-sat) ; assumptions
(assert (not (and (= (= action 1) context)
                  (= (= action 2) (and (not context) pressed (not active) (<= 43 right 74))))))
(check-sat)
(pop)
; A grip starts a drag on every row. A quick grip tap has no side effects.
(push)
(assert (and (not context) pressed grip))
(check-sat) ; assumptions
(assert (distinct action (ite released 0 4)))
(check-sat)
(pop)
; A quick body click selects exactly its own occurrence.
(push)
(check-sat) ; assumptions
(assert (distinct (= action 3) (and (not context) pressed released (not remove) (not grip))))
(check-sat)
(pop)
; The pointer may be over the two-point gutters or below the last track.
(declare-const moved Bool)
(declare-const from-grip Bool)
(define-fun raw-slot () Int (div (+ py scroll) 64))
(define-fun dst () Int (ite (< raw-slot n) raw-slot (- n 1)))
(assert (and (<= 0 py) (< py viewport)))
(push)
(check-sat) ; assumptions
(assert (not (and (<= 0 dst) (< dst n) (=> (>= raw-slot n) (= dst (- n 1))))))
(check-sat)
(pop)
; A drag release cannot start a track. A stationary handle cannot reorder.
(define-fun commit () Bool (and moved (distinct dst i)))
(define-fun play () Bool (and (= dst i) (not from-grip) (not moved)))
(push)
(check-sat) ; assumptions
(assert (or (and (or from-grip moved) play) (and commit (or play (not moved)))))
(check-sat)
(pop)
; Inverse relocation maps every visible preview slot back to the same
; occurrence that will occupy it after the committed reorder.
(define-fun relocate ((p Int) (a Int) (b Int)) Int
  (ite (= p a) b (ite (and (< a p) (<= p b)) (- p 1)
      (ite (and (<= b p) (< p a)) (+ p 1) p))))
(declare-const slot Int)
(assert (and (<= 0 slot) (< slot n)))
(define-fun preview () Int (relocate slot dst i))
; At rest, opening a full gap at dst gives the same order as relocation.
(define-fun packed () Int (ite (> preview i) (- preview 1) preview))
(define-fun settled () Int (+ (* packed 64) (ite (>= packed dst) 64 0)))
(push)
(check-sat) ; assumptions
(assert (or (< preview 0) (>= preview n) (distinct (relocate preview i dst) slot)
            (and (distinct slot dst) (distinct settled (* slot 64)))))
(check-sat)
(pop)
(pop)

; Escape on a settings detail with one foreground editor, menu or Quick
; Actions panel. Custom returns to Themes first. Music sources belongs
; to General. A dismissal consumes the event before Back can run.
(declare-const tab Int)
(declare-const quick Bool)
(declare-const menu Bool)
(declare-const naming Bool)
(define-fun layers () Int (+ (ite quick 1 0) (ite menu 1 0) (ite naming 1 0)))
(define-fun escape-tab ((t Int) (overlay Bool)) Int
  (ite overlay t (ite (= t 11) 14 (ite (= t 13) 2 (ite (>= t 11) 1 (ite (>= t 4) 0 t))))))
(define-fun first-tab () Int (escape-tab tab (or quick menu naming)))
(define-fun next-tab () Int (escape-tab first-tab false))
(push)
(assert (and (<= 4 tab 14) (= layers 1)))
(check-sat) ; assumptions
(assert (or (distinct first-tab tab)
            (distinct next-tab (ite (= tab 11) 14 (ite (= tab 13) 2 (ite (> tab 11) 1 0))))
            (distinct (escape-tab next-tab false) (ite (<= tab 10) 0 (ite (= tab 13) 2 1)))))
(check-sat)
(pop)

; prompt_sheet uses two half-open 40-point targets with a 10-point gap.
; Model dispatch priority when Escape coincides with a destructive click.
(push)
(declare-const screenWidth Int)
(declare-const pointerX Int)
(declare-const cancelKey Bool)
(declare-const deletePrompt Bool)
(assert (<= 840 screenWidth 16384))
(define-fun sheetX () Int (div (- screenWidth 456) 2))
(define-fun sheetY () Int (div (- height 218) 2))
(define-fun rightEdge () Int (+ sheetX 432))
(define-fun cancelX () Int (- rightEdge 238))
(define-fun submitX () Int (- rightEdge 128))
(define-fun inFooter () Bool (and (<= (+ sheetY 154) py) (< py (+ sheetY 194))))
(define-fun cancelHit () Bool (and inFooter (<= cancelX pointerX) (< pointerX (+ cancelX 100))))
(define-fun submitHit () Bool (and inFooter (<= submitX pointerX) (< pointerX rightEdge)))
(push)
(check-sat) ; assumptions
(assert (or (< sheetX 0) (< sheetY 0) (> (+ sheetX 456) screenWidth) (> (+ sheetY 218) height)
            (< cancelX (+ sheetX 24)) (> (+ cancelX 110) submitX) (> (+ submitX 128) rightEdge)
            (and submitHit cancelHit)))
(check-sat)
(pop)
(define-fun decision () Int (ite cancelKey 0 (ite (and pressed cancelHit) 0
    (ite (and pressed submitHit) (ite deletePrompt 2 1) 3))))
(push)
(assert (or cancelKey cancelHit (not pressed) (not deletePrompt)))
(check-sat) ; assumptions
(assert (= decision 2))
(check-sat)
(pop)
(pop)

; Single-line fields. Offsets are bytes, with valid UTF-8 edit
; boundaries assumed. Track byte origins so equal byte values cannot hide a loss.
(reset)
(set-logic QF_LIA)
(declare-const cap Int)
(declare-const size Int)
(declare-const anchor Int)
(declare-const caret Int)
(declare-const inserted Int)
(declare-const k Int)
(assert (or (= cap 64) (= cap 80) (= cap 255) (= cap 280) (= cap 1024) (= cap 2048)))
(assert (and (<= 0 size cap) (<= 0 anchor size) (<= 0 caret size) (>= inserted 0)))
(define-fun low ((a Int) (b Int)) Int (ite (< a b) a b))
(define-fun high ((a Int) (b Int)) Int (ite (< a b) b a))
(define-fun lo () Int (low anchor caret))
(define-fun hi () Int (high anchor caret))
; Reversing a drag selects the same half-open interval, including empty drags.
(push)
(check-sat) ; assumptions
(assert (not (and (<= 0 lo hi size) (= lo (low caret anchor)) (= hi (high caret anchor))
                  (= (and (<= lo k) (< k hi)) (or (and (<= anchor k) (< k caret))
                                                 (and (<= caret k) (< k anchor)))))))
(check-sat)
(pop)

(define-fun kept () Int (- size (- hi lo)))
(define-fun accept () Bool (<= inserted (- cap kept)))
(define-fun after () Int (+ lo inserted))
(define-fun outSize () Int (ite accept (+ kept inserted) size))
(define-fun outAnchor () Int (ite accept after anchor))
(define-fun outCaret () Int (ite accept after caret))
; Prefix and suffix are slices of the input. New bytes have no input origin.
(define-fun origin ((p Int)) Int
  (ite (or (not accept) (< p lo)) p (ite (< p after) (- 1) (+ hi (- p after)))))
; The collapsed selection is in bounds. Every suffix byte survives in order.
(push)
(assert accept)
(check-sat) ; assumptions
(assert (not (and (= outAnchor outCaret (+ lo inserted)) (<= 0 outCaret outSize cap)
                  (= (- outSize outCaret) (- size hi))
                  (=> (and (<= hi k) (< k size))
                      (= (origin (+ outCaret (- k hi))) k)))))
(check-sat)
(pop)
; Overflow leaves every byte and the direction of the selection unchanged.
(push)
(assert (> (+ lo inserted (- size hi)) cap))
(check-sat) ; assumptions
(assert (or (distinct outSize size) (distinct outAnchor anchor) (distinct outCaret caret)
            (and (<= 0 k) (< k size) (distinct (origin k) k))))
(check-sat)
(pop)
; Deleting a selection retains every outside byte, including lo-1 and hi.
(push)
(assert (and (= inserted 0) (< lo hi) (<= 0 k) (< k size) (or (< k lo) (<= hi k))))
(define-fun shifted () Int (ite (< k lo) k (- k (- hi lo))))
(check-sat) ; assumptions
(assert (or (distinct outSize kept) (< shifted 0) (>= shifted outSize)
            (distinct (origin shifted) k)))
(check-sat)
(pop)

; A visible dialog owns even a click over an inactive part of the sheet.
; Replacing the whole page beneath it must leave the result unchanged.
(reset)
(set-logic QF_LIA)
(declare-const modal Int)
(declare-const pageA Int)
(declare-const pageB Int)
(declare-const sheet Int)
(declare-const keyAction Int)
(declare-const captured Bool)
(define-fun route ((page Int)) Int
  (ite (> keyAction 0) keyAction
    (ite (> modal 0) sheet (ite captured 1 page))))
(push)
(assert (and (<= 1 modal 7) (>= sheet 0) (>= keyAction 0) (distinct pageA pageB)))
(check-sat) ; assumptions
(assert (or (distinct (route pageA) (route pageB))
            (and (= keyAction 0) (distinct (route pageA) sheet))))
(check-sat)
(pop)

; Masked account input: a printable ASCII byte maps to one UTF-8 bullet.
; Model the two spare glyphs for extending a drag beyond the viewport.
(reset)
(set-logic QF_LIA)
(declare-const n Int)
(declare-const caret Int)
(declare-const prev Int)
(declare-const room Int)
(declare-const pos Int)
(define-fun smaller ((a Int) (b Int)) Int (ite (< a b) a b))
(define-fun larger ((a Int) (b Int)) Int (ite (> a b) a b))
(define-fun span () Int (smaller n room))
(define-fun start () Int (smaller (smaller caret (- n span)) (larger prev (- caret span))))
(define-fun base () Int (larger 0 (- start 1)))
(define-fun end () Int (smaller n (+ start span 1)))
(assert (and (<= 0 caret n 2048) (<= 1 room 126) (<= 0 prev)))
(push)
(check-sat) ; assumptions
(assert (not (and (<= 0 base start caret (+ start span) end n)
                  (<= (* 3 (- end base)) 384))))
(check-sat)
(pop)
(push)
(assert (<= base pos end))
(define-fun bullet () Int (* 3 (- pos base)))
(check-sat) ; assumptions
(assert (not (and (<= 0 bullet (* 3 (- end base))) (= (+ base (div bullet 3)) pos))))
(check-sat)
(pop)
