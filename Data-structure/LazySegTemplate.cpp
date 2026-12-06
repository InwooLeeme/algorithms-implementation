template <class M>
struct lazy_seg {
	using S = typename M::S;
	using F = typename M::F;
	int n;
	vector<S> t;
	vector<F> lz;

	lazy_seg(const vector<S>& a) : n(a.size()), t(4 * n, M::e()), lz(4 * n, M::id()) {
		build(1, 0, n - 1, a);
	}
	void update(int l, int r, F f) { update(1, 0, n - 1, l, r, f); }
	S query(int l, int r) { return query(1, 0, n - 1, l, r); }

private:
	void build(int x, int lo, int hi, const vector<S>& a) {
		if (lo == hi) {
			t[x] = a[lo];
			return;
		}
		int mid = (lo + hi) / 2;
		build(x << 1, lo, mid, a);
		build(x << 1 | 1, mid + 1, hi, a);
		t[x] = M::op(t[x << 1], t[x << 1 | 1]);
	}
	void apply(int x, F f) {
		t[x] = M::mapping(f, t[x]);
		lz[x] = M::composition(f, lz[x]);
	}
	void push(int x) {
		apply(x << 1, lz[x]);
		apply(x << 1 | 1, lz[x]);
		lz[x] = M::id();
	}
	void update(int x, int lo, int hi, int l, int r, F f) {
		if (r < lo || hi < l) return;
		if (l <= lo && hi <= r) {
			apply(x, f);
			return;
		}
		push(x);
		int mid = (lo + hi) / 2;
		update(x << 1, lo, mid, l, r, f);
		update(x << 1 | 1, mid + 1, hi, l, r, f);
		t[x] = M::op(t[x << 1], t[x << 1 | 1]);
	}
	S query(int x, int lo, int hi, int l, int r) {
		if (r < lo || hi < l) return M::e();
		if (l <= lo && hi <= r) return t[x];
		push(x);
		int mid = (lo + hi) / 2;
		return M::op(query(x << 1, lo, mid, l, r), query(x << 1 | 1, mid + 1, hi, l, r));
	}
};
