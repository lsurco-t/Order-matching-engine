NAME  := orderEngine
CXX	  := c++
CXXFLAGS := -Werror -Wextra -Wall -IInclude -MMD -MP
SRC_DIR	 := src
SRC := 
OBJ_DIR  := obj
OBJ := 
DEP :=

all: $(NAME)

$(NAME) : $(OBJ)
	$(CXX) $(CXXFLAGS) -o $(NAME) $(OBJ)



clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: clean all re clean fclean