#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/pid.h>
#include <linux/capability.h>
#include <linux/errno.h>

asmlinkage long sys_hello(void) {
	printk("Hello, World!\n");
	return 0;
}



asmlinkage long sys_set_rank(pid_t pid, int rank)
{
	struct task_struct *target;

	if (pid < 0 || rank < 0 || rank > 3)
		return -EINVAL;

	if (pid == 0) {
		target = current;

	} else {
		target = find_task_by_vpid(pid);
		if (!target)
			return -ESRCH;

	}

	if (!capable(CAP_SYS_ADMIN)) {
		if (target == current) {
			if (rank > (current->rank))
				return -EPERM;

		} else if (target->real_parent == current) {

			if ((target->rank) > (current->rank) || rank > (current->rank))
				return -EPERM;

		} else {
			return -EPERM;

		}
	}

	target->rank = (unsigned char)rank;
	return 0;
}



asmlinkage long sys_get_rank(pid_t pid)
{
	struct task_struct *target;

	if (pid < 0)
		return -EINVAL;

	if (pid == 0) {
		target = current;

	} else {
		target = find_task_by_vpid(pid);
		if (!target)
			return -ESRCH;

	}


	return (long)target->rank;

}

