; Unsigned arithmetic used in app/queries, app/control and app/player_commands.
; Model all 64-bit offsets and counters, including times near wraparound.
(set-logic QF_BV)
(define-sort U () (_ BitVec 64))
(define-fun minimum ((a U) (b U)) U (ite (bvult a b) a b))
(define-fun maximum ((a U) (b U)) U (ite (bvugt a b) a b))
(define-fun zero () U (_ bv0 64))
(define-fun one () U (_ bv1 64))
(declare-const total U)
(declare-const offset U)
(declare-const limit U)
(declare-const index U)
(assert (and (bvugt limit zero) (bvule limit (_ bv100 64))))
(define-fun start () U (minimum total offset))
(define-fun end () U (bvadd start (minimum (bvsub total start) limit)))
; No wrap, no range past the library, and no oversized reply.
(push)
(check-sat) ; assumptions
(assert (or (bvugt start end) (bvugt end total) (bvugt (bvsub end start) limit)))
(check-sat)
(pop)
; A nonempty suffix makes progress. No short page skips a remaining entry.
(push)
(check-sat) ; assumptions
(assert (or (distinct (= start end) (bvuge offset total))
            (and (bvult end total) (distinct (bvsub end start) limit))))
(check-sat)
(pop)
; Every returned position round trips through the public one-based parser.
(push)
(assert (and (bvuge index start) (bvult index end)))
(define-fun position () U (bvadd index one))
(check-sat) ; assumptions
(assert (or (= position zero) (bvugt position total) (distinct (bvsub position one) index)))
(check-sat)
(pop)
; Removing any other occurrence preserves the current occurrence, even when
; entries at different positions contain the same library ID.
(declare-const removed U)
(declare-const current U)
(push)
(assert (and (bvult current total) (bvult removed total) (distinct current removed)))
(define-fun cursor () U (ite (bvult removed current) (bvsub current one) current))
(define-fun original () U (ite (bvuge cursor removed) (bvadd cursor one) cursor))
(check-sat) ; assumptions
(assert (or (bvuge cursor (bvsub total one)) (distinct original current)))
(check-sat)
(pop)
; The guarded subtraction is equivalent to a 65-bit absolute deadline test.
(declare-const sent U)
(declare-const now U)
(define-fun fresh () Bool (and (bvuge now sent) (bvult (bvsub now sent) (_ bv3000000000 64))))
(define-fun deadline () (_ BitVec 65) (bvadd ((_ zero_extend 1) sent) (_ bv3000000000 65)))
(push)
(check-sat) ; assumptions
(assert (distinct fresh (and (bvuge now sent) (bvult ((_ zero_extend 1) now) deadline))))
(check-sat)
(pop)
; Once stale, an expired request cannot become fresh on this clock.
(declare-const later U)
(push)
(assert (and (bvuge now sent) (not fresh) (bvuge later now)))
(check-sat) ; assumptions
(assert (bvult (bvsub later sent) (_ bv3000000000 64)))
(check-sat)
(pop)
; Increment/decrement saturate at the ends. Unclipped adjustments are inverses.
(declare-const level U)
(declare-const delta U)
(define-fun full () U (_ bv100 64))
(assert (and (bvule level full) (bvule delta full)))
(define-fun up () U (minimum full (bvadd level delta)))
(define-fun down () U (bvsub (maximum level delta) delta))
(push)
(check-sat) ; assumptions
(assert (or (bvugt down level) (bvugt level up) (bvugt up full)))
(check-sat)
(pop)
(push)
(check-sat) ; assumptions
(assert (or (and (bvule delta level) (distinct (bvadd down delta) level))
            (and (bvule delta (bvsub full level)) (distinct (bvsub up delta) level))))
(check-sat)
(pop)
