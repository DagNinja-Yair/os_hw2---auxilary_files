#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/pid.h>
#include <linux/capability.h>
#include <linux/errno.h>
#include <linux/list.h>
#include <linux/rcupdate.h>

// helper function 

struct task_struct* _get_task(pid_t pid) {
	
	struct task_struct *target;
	
	if (pid == 0) {
		target = current;

	} else {
		rcu_read_lock();
		target = find_task_by_vpid(pid);
		rcu_read_unlock();
		if (!target)
			return NULL;

	}
	return target;
}
long _count_subtree_rank_recursive(struct task_struct* root, int min_rank);

asmlinkage long sys_hello(void) {
	printk("Hello, World!\n");
	return 0;
}



asmlinkage long sys_set_rank(pid_t pid, int rank)
{
	struct task_struct *target;

	if (pid < 0 || rank < 0 || rank > 3)
		return -EINVAL;

/*
	if (pid == 0) {
		target = current;

	} else {
		target = find_task_by_vpid(pid);
		if (!target)
			return -ESRCH;

	}
*/
	target = _get_task(pid);
	if (!target)
		return -ESRCH;
	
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

/*
	if (pid == 0) {
		target = current;

	} else {
		target = find_task_by_vpid(pid);
		if (!target)
			return -ESRCH;

	}
*/
	target = _get_task(pid);
	if (!target)
		return -ESRCH;


	return (long)target->rank;

}

long _count_subtree_rank_recursive(struct task_struct* root, int min_rank)
{
	struct task_struct* child;
	long count = 0;
	// assumes we have valid task_struct
	
	// check if root is zombie
	if (root->exit_state == EXIT_ZOMBIE || root->exit_state == EXIT_DEAD) {
		return count;
	}
	// check rank of root
	if ((int)(root->rank) >= min_rank) {
		count++;
	}
	// loop over children: for each child, recurse
	
	list_for_each_entry (child, &(root->children), sibling) {
		count += _count_subtree_rank_recursive(child, min_rank);
	}
	
	return count;
}

asmlinkage long sys_count_subtree_rank(pid_t pid, int min_rank) 
{
	struct task_struct *root;
	long count = 0;
	
	if (pid < 0 || min_rank < 0 || min_rank > 3) {
		return -EINVAL;
	}
	
	root = _get_task(pid);
	if (!root)
		return -ESRCH;
	
	rcu_read_lock();
	count = _count_subtree_rank_recursive(root, min_rank);
	rcu_read_unlock();
	return count;
}

asmlinkage long sys_get_nearest_superior(void) {
	
	int cur_rank = current->rank;
	struct task_struct* cur_parent = current->parent;
	
	while(cur_parent->tgid != 0) {
		if (cur_parent->rank > cur_rank) {
			return cur_parent->tgid;
		}
		rcu_read_lock();
		cur_parent = cur_parent->parent;
		rcu_read_unlock();
	}
	return -ESRCH;
}

