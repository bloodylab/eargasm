; stream_range.blood. Model parsed byte positions and lengths in integers.
(set-logic QF_LIA)
(define-fun minimum ((a Int) (b Int)) Int (ite (< a b) a b))
(define-fun window () Int 131072)
(declare-const total Int)
(declare-const first Int)
(declare-const ceiling Int)
(declare-const jump Bool)
; The estimated bytes for eight seconds may be inaccurate or unknown.
(declare-const estimate Int)
(assert (and (<= 0 first) (< first ceiling) (<= ceiling total 8589934592) (>= estimate 0)))
(define-fun steady () Int (minimum window (ite (< estimate 32768) 32768 estimate)))
(define-fun size () Int (ite (= first 0) 65536 (ite jump (minimum 65536 steady) steady)))
(define-fun last () Int (- (+ first (minimum size (- ceiling first))) 1))
; range_end respects both the request and the first cached byte ahead.
(push)
(check-sat) ; assumptions
(assert (not (and (<= first last) (< last ceiling) (<= (+ 1 (- last first)) size) (<= size window)
                  (=> (or jump (= first 0)) (<= size 65536))
                  (or (= (+ last 1) ceiling) (= (+ 1 (- last first)) size)))))
(check-sat)
(pop)

; One range_slot iteration. On a miss, the next request still makes
; progress and cannot overlap the block checked here.
(declare-const cached Int)
(declare-const cached-end Int)
(assert (and (<= 0 cached) (< cached cached-end) (<= cached-end total)))
(define-fun hit () Bool (and (<= cached first) (< first cached-end)))
(define-fun next-ceiling () Int (ite (< first cached) (minimum ceiling cached) ceiling))
(push)
(assert (not hit))
(check-sat) ; assumptions
(assert (not (and (< first next-ceiling) (<= next-ceiling ceiling)
                  (or (<= cached-end first) (<= next-ceiling cached)))))
(check-sat)
(pop)

; decoder_range turns an open or explicit end into an exclusive limit.
(declare-const open-ended Bool)
(declare-const requested Int)
(assert (<= first requested 18446744073709551615))
(define-fun end () Int (ite open-ended (- total 1) requested))
(define-fun limit () Int (+ 1 (minimum end (- total 1))))
(push)
(check-sat) ; assumptions
(assert (not (and (< first limit) (<= limit total)
                  (= limit (ite (or open-ended (>= requested total)) total (+ requested 1))))))
(check-sat)
(pop)

; decoder_step uses the same slice arithmetic for the head (base zero)
; and a cached or freshly fetched range containing the current offset.
(declare-const base Int)
(declare-const count Int)
(declare-const offset Int)
(assert (and (<= first offset) (< offset limit) (<= 0 base offset)
             (< offset (+ base count)) (<= (+ base count) total) (<= count window)))
(define-fun low () Int (- offset base))
(define-fun high () Int (minimum count (- limit base)))
(define-fun next () Int (+ offset (- high low)))
(push)
(check-sat) ; assumptions
(assert (not (and (<= 0 low) (< low high) (<= high count) (< offset next)
                  (= next (minimum limit (+ base count))) (<= (- next offset) window))))
(check-sat)
(pop)

(reset)
; feed_stream. A deck change or unbuffered seek increments the ticket.
; A retained seek updates both seek counters, so seek-changed stays false.
; A failed enqueue returns before writing or reading.
(set-logic QF_LIA)
(declare-const was-active Bool)
(declare-const active Bool)
(declare-const deck-changed Bool)
(declare-const seek-changed Bool)
(declare-const enqueued Bool)
(declare-const finished Bool)
(declare-const ticket Int)
(declare-const reply Int)
(assert (and (<= 0 ticket) (< ticket 18446744073709551615) (>= reply 0)))
(define-fun change () Bool
  (or (distinct active was-active) (and active (or deck-changed seek-changed))))
(define-fun proceed () Bool (or (not change) enqueued))
(define-fun owner () Int (ite change (+ ticket 1) ticket))
(define-fun done () Bool (and (not change) finished))
(define-fun accept () Bool (and proceed active (= reply owner) (not done)))
; A fresh seek on the same deck accepts its own first reply after EOF.
(push)
(assert (and active was-active (not deck-changed) seek-changed finished accept))
(check-sat) ; example
(pop)
; No stale reply or reply to a stopped or finished playhead can be applied.
(push)
(check-sat) ; assumptions
(assert (and accept (or (< reply ticket) (and change (<= reply ticket))
                        (not active) (and finished (not change)))))
(check-sat)
(pop)
; Replacing the session clears pending PCM. Neither a full mailbox nor a
; successful change can send bytes from the old block to the new playhead.
(declare-const remaining Int)
(assert (>= remaining 0))
(define-fun pending () Int (ite (and change enqueued) 0 remaining))
(define-fun write-old () Bool (and proceed (> pending 0)))
(push)
(check-sat) ; assumptions
(assert (and change (or write-old (and (not enqueued) accept))))
(check-sat)
(pop)

(reset)
; One eg_stream_write and the following feed_stream decision. The mixer
; snapshot respects capacity and each stereo s16le frame occupies four bytes.
(set-logic QF_LIA)
(define-fun minimum ((a Int) (b Int)) Int (ite (< a b) a b))
(declare-const retained Int)
(declare-const written Int)
(declare-const end Int)
(declare-const frames Int)
(declare-const used Int)
(declare-const ready Bool)
(assert (and (<= 0 retained written end 4294967295) (<= (- written retained) 131072)
             (<= 0 used) (< used frames) (<= frames (* 48000 86400))))
(define-fun space () Int (minimum (- 131072 (- written retained)) (- end written)))
(define-fun count () Int (ite ready (minimum (- frames used) space) 0))
(define-fun published () Int (+ written count))
(define-fun bytes-used () Int (+ (* 4 used) (* 4 count)))
(define-fun can-receive () Bool (>= bytes-used (* 4 frames)))
; A partial write into a ring spanning its wrap is possible.
(push)
(assert (and (> count 0) (not can-receive) (< retained 131072) (> published 131072)))
(check-sat) ; example
(pop)
; Publication remains within the allocated ring and the deck's frame domain.
(push)
(check-sat) ; assumptions
(assert (not (and (<= written published end) (<= (- published retained) 131072))))
(check-sat)
(pop)
; No newly published frame overwrites a retained sample, even across wrap.
(push)
(declare-const read-index Int)
(declare-const write-index Int)
(assert (and (<= retained read-index) (< read-index written)
             (<= written write-index) (< write-index published)))
(check-sat) ; assumptions
(assert (= (mod read-index 131072) (mod write-index 131072)))
(check-sat)
(pop)
; The next reply, including EOF, must wait until the entire block is written.
(push)
(check-sat) ; assumptions
(assert (or (> bytes-used (* 4 frames)) (< bytes-used (* 4 used))
            (distinct can-receive (= count (- frames used)))))
(check-sat)
(pop)

; eg_stream_seek. Retain the old lower bound as the new start, even for
; a rewind over a full ring. No new frame is published during the seek.
(declare-const target Int)
(define-fun lower () Int (ite (> (- target 4008) retained) (- target 4008) retained))
(push)
(assert (and (<= retained target) (< target written)))
(check-sat) ; assumptions
(assert (not (and (<= retained lower target) (<= 1 (- written lower) 131072)
                  (<= (+ written (- 131072 (- written lower))) (+ target 131072)))))
(check-sat)
(pop)
