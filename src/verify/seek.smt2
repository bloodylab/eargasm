; IEEE binary32 model of player_seek and jump. Finite, nonnegative inputs
; after parsing. The decoder owns the actual sample position.
(set-logic QF_FP)
(define-sort F () (_ FloatingPoint 8 24))
(define-fun z () F (_ +zero 8 24))
(define-fun cap () F ((_ to_fp 8 24) RNE 864000.0))
(define-fun pad () F ((_ to_fp 8 24) RNE 0.05))
(declare-const elapsed F)
(declare-const length F)
(declare-const delta F)
(declare-const forward Bool)
(assert (and (fp.geq length z) (fp.leq length cap)
             (fp.geq elapsed z) (fp.leq elapsed length)
             (fp.geq delta z) (fp.leq delta cap)))
(define-fun back () F (fp.max z (fp.sub RNE elapsed delta)))
(define-fun ahead () F (fp.add RNE elapsed delta))
(define-fun last () F (fp.max z (fp.sub RNE length pad)))
(define-fun request () F (ite forward ahead back))
(define-fun target () F (fp.min last (fp.max z request)))
; Raw deltas move in the selected direction and never produce nonfinite data.
(push)
(check-sat) ; assumptions
(assert (not (and (fp.leq z back) (fp.leq back elapsed) (fp.leq elapsed ahead) (not (fp.isInfinite ahead)))))
(check-sat)
(pop)
; Nonempty recordings always leave room before EOF after clamping.
(push)
(assert (fp.gt length z))
(check-sat) ; assumptions
(assert (not (and (fp.geq target z) (fp.lt target length))))
(check-sat)
(pop)
; A seek within the permitted region is unchanged, including signed zero.
(push)
(assert (fp.leq request last))
(check-sat) ; assumptions
(assert (not (fp.eq target request)))
(check-sat)
(pop)
; Rewinding by at least the elapsed duration reaches the start.
(push)
(assert (and (not forward) (fp.geq delta elapsed)))
(check-sat) ; assumptions
(assert (not (fp.isZero target)))
(check-sat)
(pop)
