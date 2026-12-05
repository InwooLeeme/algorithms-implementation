namespace poly {
namespace internal {
using u32 = unsigned;
using u64 = unsigned long long;
using cpx = complex<double>;

template <u32 MOD>
u32 pow_mod(u64 a, u64 e) {
	u64 r = 1;
	for (a %= MOD; e; e >>= 1, a = a * a % MOD)
		if (e & 1) r = r * a % MOD;
	return r;
}

template <u32 MOD, u32 G>
struct ntt_info {
	vector<u32> rt{0, 1}, irt{0, 1};
	void reserve(int n) {
		int m = rt.size();
		if (m >= n) return;
		rt.resize(n), irt.resize(n);
		for (int len = m * 2; len <= n; len <<= 1) {
			int h = len / 2;
			u32 w = pow_mod<MOD>(G, (MOD - 1) / len), iw = pow_mod<MOD>(w, MOD - 2);
			rt[h] = irt[h] = 1;
			for (int j = 1; j < h; j++) {
				rt[h + j] = (u64)rt[h + j - 1] * w % MOD;
				irt[h + j] = (u64)irt[h + j - 1] * iw % MOD;
			}
		}
	}
};

template <u32 MOD, u32 G>
ntt_info<MOD, G>& get_info(int n) {
	static ntt_info<MOD, G> info;
	info.reserve(n);
	return info;
}

template <u32 MOD, u32 G>
void butterfly(vector<u32>& a) {
	int n = a.size();
	const auto& rt = get_info<MOD, G>(n).rt;
	for (int len = n; len >= 2; len >>= 1) {
		int h = len / 2;
		for (int i = 0; i < n; i += len)
			for (int j = 0; j < h; j++) {
				u32 u = a[i + j], v = a[i + j + h];
				a[i + j] = u + v >= MOD ? u + v - MOD : u + v;
				a[i + j + h] = (u64)(u + MOD - v) * rt[h + j] % MOD;
			}
	}
}

template <u32 MOD, u32 G>
void butterfly_inv(vector<u32>& a) {
	int n = a.size();
	const auto& irt = get_info<MOD, G>(n).irt;
	for (int len = 2; len <= n; len <<= 1) {
		int h = len / 2;
		for (int i = 0; i < n; i += len)
			for (int j = 0; j < h; j++) {
				u32 u = a[i + j], v = (u64)a[i + j + h] * irt[h + j] % MOD;
				a[i + j] = u + v >= MOD ? u + v - MOD : u + v;
				a[i + j + h] = u >= v ? u - v : u + MOD - v;
			}
	}
	u32 ni = pow_mod<MOD>(n, MOD - 2);
	for (u32& x : a) x = (u64)x * ni % MOD;
}

vector<cpx>& fft_roots(int n) {
	static vector<cpx> rt{cpx(0), cpx(1)};
	int m = rt.size();
	if (m < n) {
		rt.resize(n);
		const double PI = acos(-1);
		for (int len = m * 2; len <= n; len <<= 1)
			for (int j = 0; j < len / 2; j++) rt[len / 2 + j] = polar(1.0, 2 * PI * j / len);
	}
	return rt;
}

void fft(vector<cpx>& a) {
	int n = a.size();
	const auto& rt = fft_roots(n);
	for (int len = n; len >= 2; len >>= 1) {
		int h = len / 2;
		for (int i = 0; i < n; i += len)
			for (int j = 0; j < h; j++) {
				cpx u = a[i + j], v = a[i + j + h];
				a[i + j] = u + v;
				a[i + j + h] = (u - v) * rt[h + j];
			}
	}
}

void ifft(vector<cpx>& a) {
	int n = a.size();
	const auto& rt = fft_roots(n);
	for (int len = 2; len <= n; len <<= 1) {
		int h = len / 2;
		for (int i = 0; i < n; i += len)
			for (int j = 0; j < h; j++) {
				cpx u = a[i + j], v = a[i + j + h] * conj(rt[h + j]);
				a[i + j] = u + v;
				a[i + j + h] = u - v;
			}
	}
	for (cpx& x : a) x /= n;
}
}

template <unsigned MOD = 998244353, unsigned G = 3, class T>
vector<T> convolution(const vector<T>& a, const vector<T>& b) {
	using namespace internal;
	int n = a.size(), m = b.size();
	if (!n || !m) return {};
	auto reduce = [](T x) {
		ll r = (ll)(x % (T)MOD);
		return u32(r < 0 ? r + MOD : r);
	};
	vector<u32> fa(n), fb(m);
	for (int i = 0; i < n; i++) fa[i] = reduce(a[i]);
	for (int i = 0; i < m; i++) fb[i] = reduce(b[i]);
	if (min(n, m) <= 60) {
		vector<u32> c(n + m - 1);
		for (int i = 0; i < n; i++)
			for (int j = 0; j < m; j++) c[i + j] = (c[i + j] + (u64)fa[i] * fb[j]) % MOD;
		return vector<T>(c.begin(), c.end());
	}
	int sz = 1;
	while (sz < n + m - 1) sz <<= 1;
	bool same = a == b;
	fa.resize(sz);
	butterfly<MOD, G>(fa);
	if (same) {
		for (u32& x : fa) x = (u64)x * x % MOD;
	} else {
		fb.resize(sz);
		butterfly<MOD, G>(fb);
		for (int i = 0; i < sz; i++) fa[i] = (u64)fa[i] * fb[i] % MOD;
	}
	butterfly_inv<MOD, G>(fa);
	return vector<T>(fa.begin(), fa.begin() + n + m - 1);
}

template <class T>
vector<ll> convolution_fft(const vector<T>& a, const vector<T>& b) {
	using namespace internal;
	int n = a.size(), m = b.size();
	if (!n || !m) return {};
	vector<ll> ret(n + m - 1);
	if (min(n, m) <= 60) {
		for (int i = 0; i < n; i++)
			for (int j = 0; j < m; j++) ret[i + j] += (ll)a[i] * b[j];
		return ret;
	}
	int sz = 1;
	while (sz < n + m - 1) sz <<= 1;
	vector<cpx> p(sz);
	for (int i = 0; i < n; i++) p[i].real(a[i]);
	for (int i = 0; i < m; i++) p[i].imag(b[i]);
	fft(p);
	for (cpx& x : p) x *= x;
	ifft(p);
	for (int i = 0; i < n + m - 1; i++) ret[i] = llround(p[i].imag() / 2);
	return ret;
}
}
