/* std::move_only_function where the standard library has it, and a small stand-in where it doesn't yet (Android's libc++):
   a callable that owns what it captured and can only be moved, so a job can hold a unique_ptr or a promise
*/
#pragma once
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

namespace RetroFuturaGUI
{
#if defined(__cpp_lib_move_only_function)
    template<typename Signature>
    using MoveOnlyFunction = std::move_only_function<Signature>;
#else
    template<typename Signature>
    class MoveOnlyFunction;

    template<typename Result, typename... Arguments>
    class MoveOnlyFunction<Result(Arguments...)>
    {
    public:
        MoveOnlyFunction() = default;
        MoveOnlyFunction(std::nullptr_t) {}

        template<typename Callable> requires (!std::is_same_v<std::remove_cvref_t<Callable>, MoveOnlyFunction> && std::is_invocable_r_v<Result, std::decay_t<Callable>&, Arguments...>)
        MoveOnlyFunction(Callable&& callable)
        : _callable(std::make_unique<Model<std::decay_t<Callable>>>(std::forward<Callable>(callable)))
        {
        }

        MoveOnlyFunction(MoveOnlyFunction&&) noexcept = default;
        MoveOnlyFunction& operator =(MoveOnlyFunction&&) noexcept = default;
        MoveOnlyFunction(const MoveOnlyFunction&) = delete;
        MoveOnlyFunction& operator =(const MoveOnlyFunction&) = delete;

        /// @brief Calls what it holds. Calling an empty one throws, where std::move_only_function's is undefined
        Result operator ()(Arguments... arguments)
        {
            if(!_callable)
                throw std::bad_function_call();

            return _callable->Call(std::forward<Arguments>(arguments)...);
        }

        explicit operator bool() const
        {
            return _callable != nullptr;
        }

    private:
        struct Concept
        {
            virtual ~Concept() = default;
            virtual Result Call(Arguments&&... arguments) = 0;
        };

        template<typename Callable>
        struct Model final : Concept
        {
            template<typename Given>
            explicit Model(Given&& given) : _Callable(std::forward<Given>(given)) {}

            Result Call(Arguments&&... arguments) override
            {
                return std::invoke(_Callable, std::forward<Arguments>(arguments)...);
            }

            Callable _Callable;
        };

        std::unique_ptr<Concept> _callable {};
    };
#endif
}
