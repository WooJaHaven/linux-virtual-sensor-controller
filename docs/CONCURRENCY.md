# Concurrency

- `mutex` protects driver configuration, latest sample and statistics.
- `spinlock_irqsave` protects the bounded sample ring buffer.
- `wait_queue_head_t` coordinates blocking reads and poll readiness.
- `delayed_work` produces synthetic samples outside user context.
- teardown uses `cancel_delayed_work_sync()` before releasing resources.
