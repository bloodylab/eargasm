; One playback step after an optional settings change and deck adoption.
; On exit a handoff already taken by the mixer is reconciled BEFORE toggling.
(set-logic QF_LIA)
(declare-const session Bool)
(declare-const hidden Bool)
(declare-const toggle Bool)
(declare-const reconcile Bool)
(declare-const adopt Bool)
(declare-const counted Bool)
(declare-const qualified Bool)
(declare-const configured Bool)
(declare-const server Bool)
(declare-const elapsed Int)
(declare-const delta Int)
(assert (and (>= elapsed 0) (>= delta 0) (<= delta 2000)))
(assert (=> reconcile (and toggle session)))
(define-fun active () Bool (xor session toggle))
(define-fun prior () Bool (ite reconcile session hidden))
(define-fun latched () Bool (ite (and toggle active) true prior))
(define-fun protected () Bool (ite adopt active latched))
(define-fun record () Bool (not (or active protected)))
(define-fun initial () Int (ite (or adopt reconcile) 0 elapsed))
(define-fun total () Int (ite record (+ initial delta) initial))
(define-fun start () Bool (and record (or adopt reconcile (not counted))))
(define-fun playingNow () Bool (and record configured))
(define-fun submit () Bool (and record qualified (or configured server)))
(define-fun effect () Bool (or start (distinct total initial) playingNow submit))

; Privacy suppresses all modeled effects even across a fresh adoption.
(push)
(assert active)
(check-sat) ; assumptions
(assert effect)
(check-sat)
(pop)
; A private deck stays protected after exit, including a late handoff.
(push)
(assert (and session toggle (or hidden reconcile) (not adopt)))
(check-sat) ; assumptions
(assert effect)
(check-sat)
(pop)
; Induction step for later ticks on the same protected deck.
(push)
(assert (and hidden (not adopt) (not toggle)))
(check-sat) ; assumptions
(assert (or effect (not protected)))
(check-sat)
(pop)
; Public adoption forgets prior private time and permits normal reporting.
(push)
(assert (and adopt (not active)))
(check-sat) ; assumptions
(assert (or (not start) (distinct total delta) (distinct playingNow configured)
            (distinct submit (and qualified (or configured server)))))
(check-sat)
(pop)
; An uninterrupted public deck integrates once without a duplicate start.
(push)
(assert (and (not session) (not toggle) (not hidden) (not adopt) counted))
(check-sat) ; assumptions
(assert (or start (distinct total (+ elapsed delta))))
(check-sat)
(pop)
