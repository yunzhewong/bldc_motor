#pragma once

template <typename T> struct Option {
    private:
        T m_value;
        bool m_valid;

    public:
		static Option some(T value) {
			Option o;
			o.m_value = value;
			o.m_valid = true;
			return o;
		}

		static Option none() {
			Option o;
			o.m_valid = false;
			return o;
		}

        T get_value() {
            return m_value;
        }

        T& get_value_ref() {
            return m_value;
        }

        bool is_some() {
            return m_valid;
        }

        bool is_none() {
            return !m_valid;
        }
};

template <typename T, typename E> struct Result {
    private:
        T m_ok;
        E m_err;
        bool m_is_successful;

    public:
        static Result ok(T value) {
            Result r;
            r.m_ok = value;
            r.m_is_successful = true;
            return r;
        }

		static Result error(E error) {
			Result r;
			r.m_err = error;
			r.m_is_successful = false;
			return r;
		}

        bool is_err() {
            return !m_is_successful;
        } 

        bool is_ok() {
            return m_is_successful;
        }

        const T& get_ok() {
            return m_ok;
        }

        const E& get_err() {
            return m_err;
        }
};

template <typename T> struct Slice {
    T* data;
    int length;
};