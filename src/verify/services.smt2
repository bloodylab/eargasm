; host/server_playback.saved_track after successful merge. Count invalidations
; since issue separately, excluding counter overflow. Clear affects both.
(set-logic QF_LIA)
(declare-const server Int)
(declare-const queue Int)
(declare-const transport Int)
(declare-const clears Int)
(declare-const intent Int) ; 0 library, 1 play, 2 queue
(assert (and (<= 0 intent 2) (<= 0 server) (<= 0 queue)
             (<= 0 transport) (<= 0 clears)
             (<= (+ server transport clears) 18446744073709551615)
             (<= (+ queue clears) 18446744073709551615)))
(define-fun ticket ((s Int) (q Int)) Int (ite (= intent 2) q s))
(define-fun apply-action () Bool
  (and (distinct intent 0)
       (= (ticket server queue) (ticket (+ server transport clears) (+ queue clears)))))
; Witness a queue request surviving a transport change.
(push)
(assert (and (= intent 2) (> transport 0) apply-action))
(check-sat) ; example
(pop)
; A clear revokes all actions even if the other counter aliases the old ticket.
(push)
(check-sat) ; assumptions
(assert (and (> clears 0) apply-action))
(check-sat)
(pop)
; With no clear, transport changes revoke only play, never queue or enable save-only.
(push)
(check-sat) ; assumptions
(assert (and (= clears 0)
             (not (= apply-action (or (= intent 2) (and (= intent 1) (= transport 0)))))))
(check-sat)
(pop)

(reset)
; app/server_playlists.server_list_action. A draft comes from Preview.
; valid means playlist_problem is empty at confirmation, regardless of earlier UI state.
(set-logic QF_UF)
(declare-const visible Bool)
(declare-const busy Bool)
(declare-const selecting Bool)
(declare-const draft Bool)
(declare-const valid Bool)
(declare-const close Bool)
(declare-const cancel Bool)
(assert (not (and close cancel)))
(define-fun confirm ((v Bool) (b Bool) (s Bool) (d Bool) (ok Bool)) Bool
  (and v (not b) s d ok))
(define-fun send () Bool
  (and (not close) (not cancel) (confirm visible busy selecting draft valid)))
(define-fun discard () Bool (and visible (or close (and (not busy) cancel))))
(define-fun selecting-after () Bool (and selecting (not (or discard send))))
(define-fun draft-after () Bool (and draft (not (or discard send))))
; Reopen the dialog, complete any pending operation and assume validation succeeds.
(define-fun retry () Bool (confirm true false selecting-after draft-after true))
; Witness a successful confirm.
(push)
(assert send)
(check-sat) ; example
(pop)
; Closing or cancelling an active draft prevents later confirmation.
(push)
(check-sat) ; assumptions
(assert (and visible (not busy) (or close cancel) (or send retry)))
(check-sat)
(pop)
; No second enqueue of the same draft even after a timeout releases busy.
(push)
(check-sat) ; assumptions
(assert (and send retry))
(check-sat)
(pop)
; Validation failure preserves the draft and allows a later valid confirmation.
(push)
(check-sat) ; assumptions
(assert (and visible (not busy) selecting draft (not valid) (not close) (not cancel)
             (or send (not retry))))
(check-sat)
(pop)
