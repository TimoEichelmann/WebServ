# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: timo <timo@student.42.fr>                  +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2025/05/16 13:36:00 by helensirenk       #+#    #+#              #
#    Updated: 2025/06/18 12:36:49 by timo             ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

CXX = c++
CXXFLAGS = -Wall -Wextra -Werror -Iincludes -g -std=c++98

SRCS_DIR = ./server/srcs
INCLUDES_DIR = ./server/includes
#SRCS = Common.cpp Config.cpp ConfigParser.cpp Tokenizer.cpp test_config_parser.cpp server_polling.cpp
TEST_SRCS = $(filter-out $(SRCS_DIR)/test_%.cpp $(SRCS_DIR)/main.cpp, $(wildcard $(SRCS_DIR)/*.cpp))
TEST_OBJS = $(TEST_SRCS:$(SRCS_DIR)/%.cpp=%.o)

# Main program
MAIN_SRCS = $(TEST_SRCS) $(SRCS_DIR)/main.cpp
MAIN_OBJS = $(MAIN_SRCS:$(SRCS_DIR)/%.cpp=%.o)

NAME = webserv

# Test programs
TEST_NAME = test_polling
POLLING_SRCS = $(TEST_SRCS) $(SRCS_DIR)/test_polling.cpp 
POLLING_OBJS = $(POLLING_SRCS$(SRCS_DIR)%.cpp=%.o)

all: $(NAME)

$(NAME): $(MAIN_OBJS)
	$(CXX) $(CXXFLAGS) -o $(NAME) $(MAIN_OBJS)

test: $(TEST_OBJS)
	$(CXX) $(CXXFLAGS) -o $(TEST_NAME) $(POLLING_OBJS)

%.o: $(SRCS_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f *.o

fclean: clean
	rm -f $(NAME) $(TEST_NAME)

re: fclean all

# Phony targets
.PHONY: all clean fclean re