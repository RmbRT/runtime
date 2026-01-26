#ifndef __xyz_syscall_hpp_defined
#define __xyz_syscall_hpp_defined


template<class Ret, class ...Args>
// Returns the slot to listen for the result.
static inline u16 issue_seq_syscall(Ret (*fn)(Args...), Args... args)
{
	u16 start = __seq_syscall_slots_issued;
	union SyscallSlot * slot = &__seq_syscall_slots[start];

	slot->call = SyscallIssue{(u16)fn, sizeof...(Args)};
	u16 i = 1; (new (&slot[(u16) i++]) SyscallSlot((Args&&)args), ...);

	__seq_syscall_slots_issued = start + (1 + sizeof...(Args));
	__seq_syscalls_issued++;

	return start + sizeof...(Args);
}

#endif