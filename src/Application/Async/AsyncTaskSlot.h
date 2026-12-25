#pragma once

#include <QCoreApplication>
#include <QMetaObject>
#include <QScopeGuard>
#include <QString>

#include <atomic>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <utility>

#include "Application/Async/TaskHandle.h"
#include "Core/Error/ErrorCode.h"
#include "Core/Result/Result.h"

namespace Application::Async {

/**
 * @brief Reusable single-slot concurrency gate for shared_ptr-managed QObject Application services.
 *
 * Encapsulates:
 * - Safe weak_from_this().lock() shared-ownership check
 * - Atomic single-flight occupancy guard
 * - Main-thread-affine state change signal emission (Qt::QueuedConnection)
 * - Exception-safe RAII rollback via qScopeGuard
 * - Thread-safe TaskHandle storage and cancellation
 */
class AsyncTaskSlot {
public:
    AsyncTaskSlot() = default;
    AsyncTaskSlot(const AsyncTaskSlot&) = delete;
    AsyncTaskSlot& operator=(const AsyncTaskSlot&) = delete;

    bool isActive() const noexcept
    {
        return m_active.load(std::memory_order_acquire);
    }

    void cancel()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_handle.isValid()) {
            m_handle.cancel();
        }
    }

    template <typename ResultT, typename OwnerT, typename EmitFn, typename DispatchFn, typename CallbackFn>
    [[nodiscard]] TaskHandle launch(
        OwnerT* owner,
        const QString& ownershipErrorMessage,
        const QString& alreadyRunningMessage,
        const QString& dispatchErrorPrefix,
        EmitFn&& emitStateChanged,
        DispatchFn&& dispatchFn,
        CallbackFn&& callback)
    {
        auto self = owner->weak_from_this().lock();
        if (!self) {
            if (callback) {
                callback(Core::Result<ResultT>::failure(
                    Core::Error::ErrorCode::InvalidState,
                    ownershipErrorMessage));
            }
            return TaskHandle{};
        }

        bool expected = false;
        if (!m_active.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
            if (callback) {
                callback(Core::Result<ResultT>::failure(
                    Core::Error::ErrorCode::InvalidState,
                    alreadyRunningMessage));
            }
            return TaskHandle{};
        }

        auto emitCopy = std::forward<EmitFn>(emitStateChanged);
        QMetaObject::invokeMethod(
            self.get(),
            [self, emitCopy]() { emitCopy(*self, true); },
            Qt::QueuedConnection);

        auto releaseAndNotify = [this, self, emitCopy]() {
            if (m_active.exchange(false, std::memory_order_acq_rel)) {
                {
                    std::lock_guard<std::mutex> lock(m_mutex);
                    m_handle = TaskHandle{};
                }
                QMetaObject::invokeMethod(
                    self.get(),
                    [self, emitCopy]() { emitCopy(*self, false); },
                    Qt::QueuedConnection);
            }
        };

        auto launchGuard = qScopeGuard(releaseAndNotify);

        try {
            auto completionCallback = [releaseAndNotify, cb = std::forward<CallbackFn>(callback)](
                                          const Core::Result<ResultT>& result) {
                releaseAndNotify();
                if (cb) {
                    cb(result);
                }
            };

            TaskHandle handle = dispatchFn(self, std::move(completionCallback));
            launchGuard.dismiss();

            if (handle.isValid()) {
                std::lock_guard<std::mutex> lock(m_mutex);
                if (m_active.load(std::memory_order_acquire)) {
                    m_handle = handle;
                }
            }
            return handle;
        } catch (const std::exception& ex) {
            if (callback) {
                callback(Core::Result<ResultT>::failure(
                    Core::Error::ErrorCode::OperationFailed,
                    QStringLiteral("%1: %2").arg(dispatchErrorPrefix, QString::fromUtf8(ex.what()))));
            }
            return TaskHandle{};
        } catch (...) {
            if (callback) {
                callback(Core::Result<ResultT>::failure(
                    Core::Error::ErrorCode::Unknown,
                    QCoreApplication::translate("AsyncTaskSlot", "%1 due to an unknown exception")
                        .arg(dispatchErrorPrefix)));
            }
            return TaskHandle{};
        }
    }

private:
    mutable std::mutex m_mutex;
    TaskHandle m_handle;
    std::atomic<bool> m_active{false};
};

} // namespace Application::Async
