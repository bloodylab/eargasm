; Five tiles per row. Integer screen coordinates in logical pixels.
(set-logic QF_NIA)
(declare-const w Int)
(declare-const i Int)
(assert (and (<= 450 w 16384) (<= 0 i 4)))
(define-fun cell ((j Int)) Int (div (* j (+ w 8)) 5))
(define-fun right () Int (- (cell (+ i 1)) 8))
(push)
(check-sat) ; assumptions
(assert (not (and (>= (- right (cell i)) 83) (<= right w)
    (= (cell 0) 0) (= (- (cell 5) 8) w) (= (+ right 8) (cell (+ i 1))))))
(check-sat)
(pop)
; 16-bit mesh indices. The last quad addresses the vertex in the far corner.
(declare-const col Int)
(declare-const row Int)
(assert (and (<= 0 col 231) (<= 0 row 143)))
(define-fun base () Int (+ col (* row 233)))
(push)
(check-sat) ; assumptions
(assert (not (and (<= 0 base) (< (+ base 234) (* 233 145) 65536))))
(check-sat)
(pop)
; Packing of the 24 detail bands into six vec4 uniforms.
(declare-const bin Int)
(assert (<= 0 bin 23))
(push)
(check-sat) ; assumptions
(assert (not (and (<= 0 (div bin 4) 5) (<= 0 (mod bin 4) 3)
    (= bin (+ (* (div bin 4) 4) (mod bin 4))))))
(check-sat)
(pop)
