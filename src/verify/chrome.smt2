; Logical layout for the desktop window, excluding mini and fullscreen.
(set-logic QF_LIA)
(declare-const width Int)
(declare-const height Int)
(assert (and (<= 840 width 16384) (<= 590 height 16384)))
(define-fun compact () Bool (< width 1050))
(define-fun rail () Int (ite compact 78 196))
(define-fun panel () Int (ite (< width 1140) 236 280))
(define-fun area () Int (- width rail panel 52))
(define-fun bottom () Int (- height 102))
(define-fun stage-bottom () Int (- height 78))
(define-fun rail-bottom () Int (- height 8))
; The three 14-point Mac controls fit above Home in both rails. AppKit's
; actual frames are independently checked in captured native windows.
(declare-const i Int)
(assert (<= 0 i 2))
(define-fun x () Int (ite compact (+ 23 (* 20 i)) (+ 30 (* 23 i))))
(push)
(check-sat) ; assumptions
(assert (or (< (- x 7) 8) (> (+ x 7) rail) (< (- 28 7) 8) (> (+ 28 7) 48)))
(check-sat)
(pop)
; Discover's heading and destinations don't intersect with the queue open.
(push)
(check-sat) ; assumptions
(assert (< area (+ 122 (ite (< area 590) (+ 89 99 144) (+ 111 118 174)))))
(check-sat)
(pop)
(declare-const mac Bool)
(define-fun inset () Int (ite mac 8 18))
; Both sidebars and the desktop player terminate on the same baseline.
; On every window, the column keeps 24 and 20 point gutters.
(define-fun left () Int (+ rail 24))
(define-fun panel-left () Int (- width panel 8))
(push)
(check-sat) ; assumptions
(assert (or (< (- rail 8) 36) (< panel 36) (< (- rail-bottom inset) 36)
            (distinct (+ bottom 94) rail-bottom) (< area 474)
            (< (- left rail) 24) (< (- panel-left left area) 20)))
(check-sat)
(pop)
; A transient notice stays in the library column at every entrance offset,
; with a full line available and at least eight points clear of transport.
(declare-const ink Int)
(declare-const lift Int)
(assert (and (>= ink 0) (<= 0 lift 8)))
(define-fun nw () Int (ite (> (+ ink 54) area) area (+ ink 54)))
(define-fun nx () Int (div (- area nw) 2))
(define-fun ny () Int (+ (- bottom 52) lift))
(push)
(check-sat) ; assumptions
(assert (or (< nx 0) (> (+ nx nw) area)
            (> (- area nw (* 2 nx)) 1)
            (< (- nw 50) (ite (< ink 424) ink 424))
            (< ny 0) (> (+ ny 36) (- bottom 8))))
(check-sat)
(pop)
; Non-bar mini: 94 points of glass. Bar mini: 118. The 24pt seek hit
; area clears the transport targets and stays entirely inside the panel.
(declare-const bar Bool)
(define-fun mh () Int (ite bar 126 102))
(define-fun playcenter () Int (+ (ite bar 33 10) 29))
(define-fun slider () Int (- mh 22))
(push)
(check-sat) ; assumptions
(assert (or (< (- slider 12) (+ playcenter 29))
            (> (+ slider 12) (- mh 8))))
(check-sat)
(pop)

; One-row transport and stage. Logical pixels, desktop minimum 840 x 590.

(define-fun minimum ((a Int) (b Int)) Int (ite (< a b) a b))
(define-fun preferred () Int (div (* width 86) 100))
(define-fun dw () Int (ite (< preferred 808) 808 (minimum 1024 preferred)))
(define-fun dl () Int (div (- width dw) 2))
(define-fun dr () Int (+ dl dw))
(define-fun play () Int (+ dl 206 (- (div dw 5) 64)))
(define-fun start () Int (+ play 146))
(define-fun volume () Int (minimum 84 (+ 42 (div (- dw 808) 5))))
(define-fun finish () Int (- dr 206 volume))
(define-fun cy () Int (+ stage-bottom 32))
; Centering, title width and independent transport targets. All secondary
; controls have 16-point half-widths. The primary button has radius 21.
(push)
(check-sat) ; assumptions
(assert (not (and (<= 16 dl) (<= 0 (- width dl dr) 1) (<= 808 dw 1024) (<= 42 volume 84)
                  (>= (- play dl 206) 97)
                  (<= (+ dl 10 (- play dl 206) 58) (- play 134))
                  (<= (- play 102) (- play 96))
                  (<= (- play 64) (- play 60))
                  (<= (- play 28) (- play 21))
                  (<= (+ play 21) (+ play 28))
                  (<= (+ play 60) (+ play 64))
                  (<= (+ play 96) (- start 49)))))
(check-sat)
(pop)
; The seek hit area is separate from adjacent controls, including at the
; narrowest volume-slider breakpoint. The dock has a gap below it.
(push)
(check-sat) ; assumptions
(assert (or (< (- finish start) 111)
            (> (+ finish 49) (+ finish 52))
            (> (+ finish 154) (- dr 51 volume))
            (> (- dr 45) (- dr 40))
            (< (- cy 32) stage-bottom) (> (+ cy 32) (- height 8))))
(check-sat)
(pop)
; A clamped playhead at either endpoint leaves the complete bubble, handle
; and 24-point high hit area in the window.
(declare-const point Int)
(assert (<= start point finish))
(push)
(check-sat) ; assumptions
(assert (or (< (- point 33) dl) (> (+ point 33) dr)
            (< (- stage-bottom 36) 0) (> (+ (- stage-bottom 36) 28) (- stage-bottom 8)) (> (+ cy 12) height)))
(check-sat)
(pop)
(declare-const solo Bool)
(define-fun side () Int (minimum 540 (div (* width 2) 5)))
(define-fun margin () Int (minimum 64 (div width 28)))
(define-fun areaW () Int (- width (ite solo 0 (+ side 32))))
(define-fun size () Int (minimum 640 (minimum (- stage-bottom 198) (div (* (- areaW 56) 5) 8))))
(define-fun sx () Int (div (- areaW (div (* size 3) 2)) 2))
(define-fun sy () Int (div (- stage-bottom size 20) 2))
; Keep the combined artwork, title and artist between navigation and dock.
(push)
(check-sat) ; assumptions
(assert (or (< size 260) (< sx 24) (< sy 82) (> (+ sy size 81) (- stage-bottom 20))
            (> (+ sx (div (* size 151) 100)) (- width 20))))
(check-sat)
(pop)
; Split layouts must reserve separate space for the album art and
; the entire right pane. The queue viewport holds at least five rows.
(push)
(assert (not solo))
(check-sat) ; assumptions
(assert (or (> (+ sx (div (* size 151) 100) 16) (- width side margin))
            (< side 336) (< (- stage-bottom 124 20) 320)))
(check-sat)
(pop)
; Two rows between the sidebars. The optional right pane can hide without
; moving the left edge. Only the stage and mini player span both columns.
(declare-const pane Bool)
(define-fun r () Int (- width (ite pane panel 0) 28))
(define-fun span () Int (- r left))
(define-fun mid () Int (div (+ left r) 2))
(define-fun tight () Bool (< span 892))
(define-fun split () Bool (< span 648))
(define-fun pad () Int (ite split 102 68))
(define-fun half () Int (minimum 360 (minimum (- mid left 347) (div (* span 183) 1000))))
(define-fun ax () Int (ite tight (+ left pad) (- mid half)))
(define-fun bx () Int (ite tight (- r pad) (+ mid half)))
(define-fun reach () Int (ite split 60 105))
(define-fun heart () Int (ite tight (minimum (+ left 222) (- mid (ite split 93 138))) (+ left 258)))
(define-fun vol () Int (ite tight (minimum 72 (- (div span 2) (ite split 205 260))) 75))
(define-fun vx () Int (- r (ite tight 42 58) vol))
(define-fun mute () Int (- vx (ite tight 20 21)))
(define-fun lyrics () Int (- mute (ite tight 66 93)))
; Track and tool hits clear primary controls. Both slider edges are usable.
(push)
(check-sat) ; assumptions
(assert (not (and (>= span 474) (<= 0 (- (+ r left) (* 2 mid)) 1)
                  (>= (- heart left (ite tight 65 90) 10) 69)
                  (<= (+ heart 28) (- mid reach)) (<= (+ mid reach) (- lyrics 16))
                  (<= 32 vol 75) (<= (+ mute 16) (- vx 3))
                  (<= (+ vx vol 3) (- r (ite tight 38 45))))))
(check-sat)
(pop)
; The seek row clears Play. When split, the outer playback modes flank
; the clock labels. In the largest layout both labels clear the wings.
(push)
(check-sat) ; assumptions
(assert (not (and (<= 198 (- bx ax) 760) (< (+ 34 21) (- 72 12))
                  (<= (+ 72 16) 94) (<= 0 (- (+ r left) (+ ax bx)) 1)
                  (< (+ left (ite tight (ite split 42 0) 286)) (- ax 54))
                  (< (+ bx 54) (- r (ite tight (ite split 42 0) 276))))))
(check-sat)
(pop)
; A clamped scrub preview is drawn above the entire dock, including Play.
(declare-const preview Int)
(assert (<= ax preview bx))
(define-fun tooltip () Int (- bottom 36))
(push)
(check-sat) ; assumptions
(assert (or (< (- preview 33) left) (> (+ preview 33) r)
            (< tooltip 0) (> (+ tooltip 28) (- bottom 8))))
(check-sat)
(pop)
