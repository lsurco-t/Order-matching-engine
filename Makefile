NAME  = orderEngine
API_SERVER = api_server
CXX	  = c++
CXXFLAGS = -Werror -Wextra -Wall -std=c++20 -Iinclude -MMD -MP -O3
LDFLAGS = -lpthread

SRC_DIR = src
SRC = $(wildcard $(SRC_DIR)/*.cpp)
OBJ_DIR = obj

# Main program objects (exclude api_server.cpp)
MAIN_SRC = $(filter-out $(SRC_DIR)/api_server.cpp, $(SRC))
MAIN_OBJ = $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(MAIN_SRC))

# API server objects (exclude main.cpp)
API_SRC = $(filter-out $(SRC_DIR)/main.cpp, $(SRC))
API_OBJ = $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(API_SRC))

DEP = $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.d, $(SRC))

all: $(NAME) $(API_SERVER)

$(NAME): $(MAIN_OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

$(API_SERVER): $(API_OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

-include $(DEP)

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME) $(API_SERVER)

re: fclean all

.PHONY: clean all re clean fclean api