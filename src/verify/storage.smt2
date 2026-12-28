; host/backups.archive. Canonical files sorted by generation, with arbitrary
; gaps. count can exceed seven after interrupted pruning.
(set-logic QF_LIA)
(declare-const count Int)
(declare-const largest Int)
(declare-const rank Int)
(assert (and (>= count 0) (>= largest count) (< largest 18446744073709551615)
             (=> (= count 0) (= largest 0)) (<= 0 rank) (<= rank count)))
(define-fun next () Int (ite (= count 0) 1 (+ largest 1)))
(define-fun pre () Int (ite (> count 7) (- count 7) 0))
(define-fun published () Int (+ (- count pre) 1))
(define-fun remaining () Int (- published (ite (>= count 7) 1 0)))
; rank count denotes the new snapshot.
(define-fun removed () Bool
  (or (< rank pre) (and (>= count 7) (= rank (- count 7)))))
; Witness an interrupted prune with a gap.
(push)
(assert (and (> count 7) (> largest count)))
(check-sat) ; example
(pop)
; The new generation is fresh and fits u64.
(push)
(check-sat) ; assumptions
(assert (not (and (> next largest) (<= next 18446744073709551615))))
(check-sat)
(pop)
; Repeated interruptions cannot accumulate a ninth file at publication.
(push)
(check-sat) ; assumptions
(assert (not (and (<= published 8) (= remaining (ite (< count 7) (+ count 1) 7)))))
(check-sat)
(pop)
; Exactly the newest seven survive, including the newly published file.
(push)
(check-sat) ; assumptions
(assert (not (= removed (>= (- count rank) 7))))
(check-sat)
(pop)

(reset)
; host/backups.save after validation and encoding. Model observations, not
; filesystem atomicity. A stamp match requires a successful stat.
(set-logic QF_UF)
(declare-const stamped Bool)
(declare-const exists-now Bool)
(declare-const matches Bool)
(declare-const archived Bool)
(declare-const readable Bool)
(declare-const identical Bool)
(declare-const archived-ok Bool)
(declare-const rechecked Bool)
(assert (=> matches exists-now))
(define-fun admitted () Bool (ite stamped matches (not exists-now)))
(define-fun compare-old () Bool (and admitted stamped (not archived)))
(define-fun unchanged () Bool (and compare-old readable identical))
(define-fun snapshot () Bool (and compare-old readable (not identical) archived-ok))
(define-fun write () Bool
  (and admitted (ite compare-old (and snapshot rechecked) true)))
; Witness a changed, previously unarchived primary reaching write.
(push)
(assert (and snapshot write))
(check-sat) ; example
(pop)
; An unexpected primary or stale/missing stamp blocks both side effects.
(push)
(check-sat) ; assumptions
(assert (and (or (distinct exists-now stamped) (and stamped (not matches)))
             (or snapshot write)))
(check-sat)
(pop)
; No overwrite of the launch state without an archive and second stamp check.
(push)
(check-sat) ; assumptions
(assert (and exists-now (not archived) write (not (and snapshot rechecked))))
(check-sat)
(pop)
; An unchanged launch state consumes neither the snapshot nor a write.
(push)
(check-sat) ; assumptions
(assert (and unchanged (or snapshot write)))
(check-sat)
(pop)
; A successful archive marks the session even if the second stat fails.
; With the same revision, retry cannot archive again.
(push)
(define-fun retry-archived () Bool (or archived snapshot))
(check-sat) ; assumptions
(assert (and snapshot (not rechecked)
             (or write (and admitted stamped (not retry-archived)))))
(check-sat)
(pop)
