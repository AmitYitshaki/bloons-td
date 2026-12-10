#pragma once
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <type_traits>

namespace bagel
{
	constexpr inline int MaxComponents = 35;
	using EntityId = unsigned short;

	using MaskType = std::conditional_t<
		MaxComponents<=8, std::uint_fast8_t,
		std::conditional_t<MaxComponents<=16, std::uint_fast16_t,
		std::conditional_t<MaxComponents<=32,std::uint_fast32_t,
			std::uint_fast64_t>>>;

	class Mask
	{
	public:
		static MaskType bit(int idx) { return MaskType{1}<<idx; }

		Mask(MaskType m) : _mask(m) {}

		void set(int idx) { _mask |= bit(idx); }

		void clear(int idx) { _mask &= ~bit(idx); }
		void clear() { _mask = 0; }

		bool test(int idx) const { return _mask & bit(idx); }
		bool test(Mask m) const { return (m._mask & _mask) == m._mask; }

		int ctz() const { return _mask ? std::countr_zero(_mask) : -1; }
	private:
		MaskType _mask;
	};

	struct Entity
	{
		EntityId id;
	};

	class NoInstance
	{
	public:
		NoInstance() = delete;
		NoInstance(const NoInstance&) = delete;
		void operator=(const NoInstance&) = delete;
	};

	template <class T, int N>
	class DynamicBag
	{
	public:
		void ensure(int idx) {
			if (idx >= _capacity) {
				_capacity *= 2;
				_arr = static_cast<T*>(std::realloc(_arr, sizeof(T) * _capacity));
			}
		}
		void push(const T& val)
		{
			if (_size == _capacity) {
				_capacity *= 2;
				_arr = static_cast<T*>(std::realloc(_arr, sizeof(T) * _capacity));
			}
			_arr[_size] = val;
			++_size;
		}
		T pop() {
			return _arr[--_size];
		}
		int size() const {
			return _size;
		}
		T& operator[](int idx) { return _arr[idx]; }
		const T& operator[](int idx) const { return _arr[idx]; }
	private:
		T*  _arr = static_cast<T*>(std::malloc(sizeof(T) * N));
		int _size = 0;
		int _capacity = N;
	};


	inline int compCounter = -1;
	template <class T>
	struct ComponentInfo : NoInstance
	{
		static inline const int Index = ++compCounter;
	};

	using DeleteFunc = void (*)(Entity);
	template <class T> struct RegisterHelper;

	template <class T>
	class DenseStore
	{
	public:
		static void add(Entity e, const T& val) {
			_bag.ensure(e.id);
			get(e) = val;
		}
		static void del(Entity) {}
		static T& get(int idx) { return _bag[idx]; }
		static T& get(Entity e) { return _bag[e.id]; }
	private:
		static inline DynamicBag<T, 100> _bag;
		__attribute__((used)) static inline RegisterHelper<T> _reg{nullptr};
	};
	template <class T>
	class TaggedStore
	{
	public:
		static void add(Entity, const T&) {	}
		static void del(Entity) {}
		static T& get(Entity) = delete;
		static T& get(int) = delete;
	private:
		__attribute__((used)) static inline RegisterHelper<T> _reg{nullptr};
	};
	template <class T>
	class SparseStore
	{
	public:
		static void add(Entity e, const T& val) {
			_comps.push(val);
			_compToId.push(e);
			_idToComp.ensure(e.id);
			_idToComp[e.id] = _comps.size()-1;
		}
		static void del(Entity e) {
			int idx = _idToComp[e.id];
			const Entity last = _compToId.pop();

			_comps[idx] = _comps.pop();
			_compToId[idx] = last;
			_idToComp[last.id] = idx;
		}
		static T& get(int idx) {
			return _comps[idx];
		}
		static T& get(Entity e) {
			return _comps[_idToComp[e.id]];
		}
	private:
		static inline DynamicBag<T, 100> _comps;
		static inline DynamicBag<Entity, 100> _compToId;
		static inline DynamicBag<int, 100> _idToComp;
		__attribute__((used)) static inline RegisterHelper<T> _reg{del};
	};

	template <class T>
	struct StoreType
	{
		using Type = DenseStore<T>;
	};


	class World : public NoInstance
	{
		static auto& _deleters() {
			static DeleteFunc
				_deleters[MaxComponents] = {nullptr};
			return _deleters;
		}
	public:
		static Entity createEntity() {
			if (_ids.size() > 0)
				return Entity{_ids.pop()};
			_masks.push({0});
			return Entity{++_nextId};
		}
		static void destroyEntity(Entity entity) {
			int ctz;
			while ((ctz = _masks[entity.id].ctz()) != -1) {
				if (_deleters()[ctz])
					_deleters()[ctz](entity);
				_masks[entity.id].clear(ctz);
			}
			_ids.push(entity.id);
		}

		template <class T>
		static void registerDeleter(DeleteFunc dfunc) {
			_deleters()[ComponentInfo<T>::Index] = dfunc;
		}

		template <class T>
		static void addComponent(Entity e, const T& val) {
			_masks[e.id].set(ComponentInfo<T>::Index);
			StoreType<T>::Type::add(e, val);
		}
		template <class T>
		static void delComponent(Entity e) {
			_masks[e.id].clear(ComponentInfo<T>::Index);
			StoreType<T>::Type::del(e);
		}
		template <class T>
		static T& getComponent(Entity e) {
			return StoreType<T>::Type::get(e);
		}

		static Mask mask(Entity e) {
			return _masks[e.id];
		}
		static int numEntities() { return _nextId; }
	private:
		static inline EntityId _nextId = -1;
		static inline DynamicBag<EntityId,50> _ids;
		static inline DynamicBag<Mask,50> _masks;
	};
	template <class T> struct RegisterHelper
	{
		explicit RegisterHelper(DeleteFunc func) {
			World::registerDeleter<T>(func);
		}
	};

	class MaskBuilder
	{
	public:
		MaskBuilder& set(int idx) {
			_m.set(idx);
			return *this;
		}
		Mask build() const { return _m; }
	private:
		Mask _m{0};
	};
}
