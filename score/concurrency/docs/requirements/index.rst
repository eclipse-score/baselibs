..
   # *******************************************************************************
   # Copyright (c) 2026 Contributors to the Eclipse Foundation
   #
   # See the NOTICE file(s) distributed with this work for additional
   # information regarding copyright ownership.
   #
   # This program and the accompanying materials are made available under the
   # terms of the Apache License Version 2.0 which is available at
   # https://www.apache.org/licenses/LICENSE-2.0
   #
   # SPDX-License-Identifier: Apache-2.0
   # *******************************************************************************

Requirements
############

.. document:: Concurrency Requirements
   :id: doc__concurrency_requirements
   :status: draft
   :version: 2
   :safety: ASIL_B
   :security: YES
   :realizes: wp__requirements_comp[version==1]
   :tags: requirements, concurrency

Functional Requirements
=======================

.. comp_req:: Asynchronous Task Execution
   :id: comp_req__concurrency__task_interface
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall allow running tasks asynchronously.

.. comp_req:: Task Cancellation
   :id: comp_req__concurrency__task_cancellation
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall allow cancelling tasks when needed.

.. comp_req:: Simple Task Implementation
   :id: comp_req__concurrency__simple_task
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall provide implementation for executing callable objects without returning results, supporting fire-and-forget asynchronous operations.

.. comp_req:: Task Result Management
   :id: comp_req__concurrency__task_result
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 2
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall provide a one-shot producer-consumer mechanism to transfer the result or error of an asynchronous operation across threads, allowing consumers to check validity, wait with cancellation or timeout, or trigger producer-side abort handling when no consumer remains.

.. comp_req:: Shared Asynchronous Result Access
   :id: comp_req__concurrency__shared_async_result
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall allow an exclusive asynchronous result handle to be converted into a shareable handle so that multiple consumers can independently access the same result.

.. comp_req:: Asynchronous Result Continuations
   :id: comp_req__concurrency__async_continuations
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall allow attaching scoped completion callbacks to an asynchronous result that are invoked once the result becomes available, or immediately if it is already available, without deadlocking when callbacks register further callbacks.

.. comp_req:: Periodic Task Execution
   :id: comp_req__concurrency__periodic_task
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 2
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall provide implementation for executing callable objects at regular intervals with configurable first execution time and period duration, terminating in a defined manner if computing the next execution time would overflow.

.. comp_req:: Delayed Task Execution
   :id: comp_req__concurrency__delayed_task
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall provide implementation for executing callable objects after a specified delay with support for early cancellation.

.. comp_req:: Executor Interface
   :id: comp_req__concurrency__executor_interface
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 2
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall provide an interface defining a common API for task submission operations, graceful shutdown, maximum concurrency level reporting, and caller-supplied memory allocator usage.

.. comp_req:: Thread Pool Implementation
   :id: comp_req__concurrency__thread_pool
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall provide implementation that manages submitted tasks in FIFO order.

.. comp_req:: Interruptible Condition Variable
   :id: comp_req__concurrency__condition_variable
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 2
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall provide an abortable mechanism for threads to wait for and be notified of conditions, deferring completion of its destruction until all active wait operations have exited.

.. comp_req:: Interruptible Wait Utilities
   :id: comp_req__concurrency__interruptible_wait
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall provide utilities offering APIs for sleep operations allowing early cancellation.

.. comp_req:: Notification Mechanism
   :id: comp_req__concurrency__notification
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 2
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall allow one thread to notify another thread once, with cancellation and timeout options, deferring completion of its destruction until all active wait operations have exited.

.. comp_req:: Synchronized Queue
   :id: comp_req__concurrency__synchronized_queue
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 2
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall provide a bounded, thread-safe container facilitating FIFO transmission of data in an N:1 communication pattern, rejecting insertions when capacity is reached or the queue no longer exists and returning no element when a read times out on an empty queue.

.. comp_req:: Exclusive Synchronized Access
   :id: comp_req__concurrency__synchronized_access
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall provide serialized, mutually exclusive access to a guarded object through a scoped access handle that holds the lock only while referencing an object, releases it automatically when the handle ends, and supports conditional transformation, chaining, and fallback operations.

.. comp_req:: Non-Blocking Synchronized Access
   :id: comp_req__concurrency__synchronized_try_lock
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   Synchronized object access shall provide a non-blocking lock acquisition operation that returns an empty pointer when the lock cannot be acquired immediately.

.. comp_req:: Timed Synchronized Access
   :id: comp_req__concurrency__synchronized_for
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   Synchronized object access shall provide a timed lock acquisition operation that returns an empty pointer when the lock cannot be acquired within the specified duration.

.. comp_req:: Deadline-Based Synchronized Access
   :id: comp_req__concurrency__synchronized_until
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   Synchronized object access shall provide a deadline-based lock acquisition operation that returns an empty pointer when the lock cannot be acquired by the specified time point.

.. comp_req:: Scoped Lock Release
   :id: comp_req__concurrency__scoped_lock_release
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall provide a scoped mechanism to temporarily release an acquired lock and reacquire it automatically when the scope ends.

.. comp_req:: Substitutable Atomic Operations
   :id: comp_req__concurrency__atomic_indirection
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall provide a zero-overhead compile-time indirection over atomic operations so that atomic accesses execute directly in production while remaining substitutable for testing.

.. comp_req:: Long-Running Threads Container
   :id: comp_req__concurrency__long_running_threads
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall provide a container for managing long-running threads, allowing addition and removal of threads.

Non-Functional Requirements
===========================

.. comp_req:: Memory Usage Control
   :id: comp_req__concurrency__memory_usage_control
   :reqtype: Non-Functional
   :security: NO
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall limit memory usage to prevent uncontrolled resource consumption.

.. comp_req:: Memory Reservation
   :id: comp_req__concurrency__memory_reservation
   :reqtype: Non-Functional
   :security: NO
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall allow reserving memory upfront for tasks to ensure predictable resource allocation.

.. comp_req:: Thread Count Reporting
   :id: comp_req__concurrency__thread_count_reporting
   :reqtype: Non-Functional
   :security: NO
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall report the maximum number of concurrent threads available for task execution.

.. comp_req:: Operation Timeout Protection
   :id: comp_req__concurrency__operation_timeout
   :reqtype: Non-Functional
   :security: NO
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall avoid indefinitely blocking, unabortable operations.

.. comp_req:: Future Error Handling
   :id: comp_req__concurrency__error_handling
   :reqtype: Non-Functional
   :security: NO
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__concurrency_library[version==2]
   :status: valid
   :version: 2
   :satisfied_by: comp__baselibs_concurrency[version==1]

   The concurrency module shall report failures using error codes with descriptive messages instead of throwing exceptions.

Assumptions of Use (AoU)
========================

.. aou_req:: Cooperative Cancellation Handling
   :id: aou_req__concurrency__coop_cancellation
   :reqtype: Functional
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1

   Users shall implement cancellation logic in long-running tasks to respond to stop_token signals.

.. aou_req:: Memory Management on Task Submission Failure
   :id: aou_req__concurrency__memory_management
   :reqtype: Functional
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1

   Users shall handle task submission failures when the bounded memory resource is exhausted and implement appropriate backpressure mechanisms.

.. aou_req:: Thread Pool Sizing
   :id: aou_req__concurrency__thread_pool_sizing
   :reqtype: Functional
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1

   Users shall size ThreadPool according to task characteristics and avoid submitting blocking tasks that will starve the thread pool.

.. aou_req:: Thread Safety
   :id: aou_req__concurrency__thread_safety
   :reqtype: Non-Functional
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1

   Users shall implement appropriate synchronization mechanisms when sharing state between tasks, as the library only guarantees thread-safe task submission and execution scheduling.

.. needextend:: c.this_doc() and (type == "comp_req" or type == "aou_req")
   :+tags: baselibs

.. needextend:: c.this_doc() and (type == "comp_req" or type == "aou_req")
   :+tags: concurrency
